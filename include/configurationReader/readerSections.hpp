//*********************************************************************************************************************************
//
// PROJECT:             General Class Library
// FILE:                configurationReader/readerSections.hpp
// SUBSYSTEM:           Configuratoin file reader
// LANGUAGE:						C++
// TARGET OS:						None.
// NAMESPACE:						GCL
// AUTHOR:							Gavin Blakeman.
// LICENSE:             GPLv2
//
//                      Copyright 2020-2024 Gavin Blakeman.
//                      This file is part of the General Class Library (GCL)
//
//                      GCL is free software: you can redistribute it and/or modify it under the terms of the GNU General
//                      Public License as published by the Free Software Foundation, either version 2 of the License, or
//                      (at your option) any later version.
//
//                      GCL is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
//                      implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
//                      for more details.
//
//                      You should have received a copy of the GNU General Public License along with GCL.  If not,
//                      see <http://www.gnu.org/licenses/>.
//
// OVERVIEW:            Implementation of a configuration file reader using supporting sections.
//
// CLASSES INCLUDED:
//
// HISTORY:             2026-12-23 GGB - parseText(): strict parsing of configuration text, with line numbers in errors;
//                                    sections() / tags() list what was read. A tag before any section no longer writes
//                                    through an uninitialised iterator (it goes into the section "").
//                      2020-04-28 GGB - File Created
//
//*********************************************************************************************************************************

#ifndef GCL_READERSECTIONS_HPP
#define GCL_READERSECTIONS_HPP

  // Standard C++ library header files

#include <concepts>
#include <cstdint>
#include <exception>
#include <fstream>
#include <filesystem>
#include <optional>
#include <string>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

  // GCL library header files.

#include "include/configurationReader/readerCore.hpp"
#include "include/error.h"
#include "include/stringFunctions.h"
#include "include/translation.h"

namespace GCL
{
  using GCL::RUNTIME_ERROR;

  /// @details  Implements standardised methods of reading configuration files. The CReaderSections reader is a derived from the
  ///           CVanillaReader class with additional behavior to manage sections.
  ///           Sections are tags that appear on a line with a tag opening and closing character. (Typically '[]').
  ///           Tag values are then
  ///           The class implements a form of .conf file that uses a 'tag [seperator] value' approach. The seperators are defined
  ///           at runtime.
  ///           Configuration files are considered to be read-only. These are designed for stand-alone non-GUI application. These
  ///           applications generally startup and run automatically while serving requests. (Servers, daemons etc) While it is
  ///           possible to implement/add methods for updating these files, if frequent parameter changes are required an settings
  ///           file that is designed for frequent changes and updates may be a better option.
  ///           The approach used to reading values is that values are read from the file they are stored in a map for later
  ///           retrieval. As the type of the value is unknown when read, the values are initially stored as strings.
  ///           Comments - Must always appear on line by themselves and the first non-white space character on the line must be
  ///                      the comment character.

  class CReaderSections : public CReaderCore
  {
  public:
    using CReaderCore::tagValueDouble;
    using CReaderCore::tagValueInt32;
    using CReaderCore::tagValueString;
    using CReaderCore::tagValueUInt16;
    using CReaderCore::tagValueUInt32;
    using CReaderCore::tagValueUInt64;

    /// @brief      Constructor for the class.
    /// @param[in]  seperatorChar: The character(s) used for seperating statements.
    /// @param[in]  commentChar: The character(s) used for indicating comments.
    /// @throws     std::bad_alloc
    /// @version    2020-11-30/GGB - Changed to suse std::filesystem.
    /// @version    2020-04-27/GGB - Function created.

    CReaderSections(std::string seperatorChar = "=",
                    std::string commentChar = "#")
      :  CReaderCore(seperatorChar, commentChar), sectionOpenChar_("["), sectionCloseChar_("]"), namespaceChar_("/")
    {
    }

    /// @brief      Constructor for the class.
    /// @param[in]  filename: The filename and path of the configuration file.
    /// @param[in]  seperatorChar: The character(s) used for seperating statements.
    /// @param[in]  commentChar: The character(s) used for indicating comments.
    /// @throws     std::bad_alloc
    /// @version    2020-11-30/GGB - Changed to suse std::filesystem.
    /// @version    2020-04-27/GGB - Function created.


    CReaderSections(explicit_path auto const &filename,
                    std::string seperatorChar = "=",
                    std::string commentChar = "#")
      :  CReaderCore(filename, seperatorChar, commentChar), sectionOpenChar_("["), sectionCloseChar_("]"), namespaceChar_("/")
    {
    }

    virtual ~CReaderSections() {}

    /// @brief  An error in configuration text (parseText()), with its line number.
    class parse_error : public std::runtime_error
    {
    public:
      parse_error(std::size_t lineNumber, std::string const &message)
        : std::runtime_error(GCL::translateFormat("line {}: {}", lineNumber, message)), lineNumber_(lineNumber)
      {
      }

      std::size_t lineNumber() const noexcept { return lineNumber_; }

    private:
      std::size_t lineNumber_;
    };

    /// @brief      Parses configuration text strictly, replacing anything read before. The values are then read with the
    ///             tagValue... functions (the file is not used).
    /// @details    Each line, after trimming whitespace, is one of:
    ///               - empty;
    ///               - a comment: it starts with the comment character(s) (a comment cannot follow a value: the value may
    ///                 contain the comment character, for example a path);
    ///               - a section: [name] (the name trimmed, not empty);
    ///               - a tag: name = value (the name and value trimmed; the name not empty; the value may be empty).
    ///             Lines may end with LF or CR LF, and a UTF-8 byte order mark at the start is skipped.
    /// @param[in]  text: The configuration text.
    /// @throws     parse_error: any other line, a tag before the first section, a section or a tag (in its section) that
    ///             appears twice.

    void parseText(std::string_view text)
    {
      if (text.starts_with("\xEF\xBB\xBF"))
      {
        text.remove_prefix(3);
      }

      sectionContainer.clear();
      order_.clear();
      fromText_ = true;

      std::size_t lineNo = 0;
      std::size_t section = 0;
      bool inSection = false;

      while (!text.empty() || (lineNo == 0))
      {
        std::size_t const end = text.find('\n');
        std::string_view const line = GCL::trim(text.substr(0, end));   // trim() removes the CR of CR LF

        text = (end == std::string_view::npos) ? std::string_view{} : text.substr(end + 1);
        lineNo++;

        if (line.empty() || line.starts_with(commentChar_))
        {
          continue;
        }
        if (line.starts_with(sectionOpenChar_))
        {
          if (!line.ends_with(sectionCloseChar_) || (line.size() < sectionOpenChar_.size() + sectionCloseChar_.size()))
          {
            throw parse_error(lineNo, GCL::translateFormat("a section line must be {}name{}", sectionOpenChar_,
                                                                 sectionCloseChar_));
          }

          std::string const name(GCL::trim(line.substr(sectionOpenChar_.size(),
                                                        line.size() - sectionOpenChar_.size() - sectionCloseChar_.size())));

          if (name.empty())
          {
            throw parse_error(lineNo, GCL::translate("the section has no name"));
          }
          for (section_t const &s : order_)
          {
            if (s.name == name)
            {
              throw parse_error(lineNo, GCL::translateFormat("section [{}] appears twice (first on line {})", name,
                                                                   s.lineNumber));
            }
          }
          order_.push_back(section_t{name, lineNo, {}});
          sectionContainer.emplace(name, tagValueContainer_t());
          section = order_.size() - 1;
          inSection = true;
          continue;
        }

        std::size_t const separator = line.find(seperatorChar_);

        if (separator == std::string_view::npos)
        {
          throw parse_error(lineNo, GCL::translateFormat("expected a section [name] or a tag name {} value",
                                                               seperatorChar_));
        }

        std::string tag(GCL::trim(line.substr(0, separator)));
        std::string value(GCL::trim(line.substr(separator + seperatorChar_.size())));

        if (tag.empty())
        {
          throw parse_error(lineNo, GCL::translate("the tag has no name"));
        }
        if (!inSection)
        {
          throw parse_error(lineNo, GCL::translateFormat("the tag '{}' is not in a section", tag));
        }

        section_t &current = order_[section];

        for (auto const &[name, firstLine] : current.tags)
        {
          if (name == tag)
          {
            throw parse_error(lineNo, GCL::translateFormat("the tag '{}' appears twice in [{}] (first on line {})", tag,
                                                                 current.name, firstLine));
          }
        }
        current.tags.emplace_back(tag, lineNo);
        sectionContainer[current.name].emplace(std::move(tag), std::move(value));
      }
      readComplete_ = true;
    }

    /// @brief    The sections read, in the order of the text. (parseText() only.)
    std::vector<std::string> sections() const
    {
      std::vector<std::string> names;

      for (section_t const &s : order_)
      {
        names.push_back(s.name);
      }
      return names;
    }

    /// @brief    The tags of a section, in the order of the text (empty if there is no such section). (parseText() only.)
    std::vector<std::string> tags(std::string_view section) const
    {
      std::vector<std::string> names;

      for (section_t const &s : order_)
      {
        if (s.name == section)
        {
          for (auto const &tag : s.tags)
          {
            names.push_back(tag.first);
          }
        }
      }
      return names;
    }

    /// @brief    The line of a section (tag empty) or of a tag in it, if parseText() read it.
    std::optional<std::size_t> lineNumber(std::string_view section, std::string_view tag = {}) const
    {
      for (section_t const &s : order_)
      {
        if (s.name == section)
        {
          if (tag.empty())
          {
            return s.lineNumber;
          }
          for (auto const &[name, line] : s.tags)
          {
            if (name == tag)
            {
              return line;
            }
          }
        }
      }
      return std::nullopt;
    }

    /// @brief      Returns a tag value.
    /// @param[in]  section: The section to search for the tag.
    /// @param[in]  tagName: The name of the tag to find.
    /// @returns    A std::optional containing the data (if found)
    /// @throws
    /// @version    2020-04-27/GGB - Function created.

    virtual std::optional<std::string> tagValueString(std::string const &section, std::string const &tagName)
    {
      return readTag(section + namespaceChar_ + tagName);
    }

    /// @brief Returns a double tag value.
    /// @param[in] section: The section to search for the tag.
    /// @param[in] tagName: The name of the tag to find.
    /// @returns A std::optional containing the data (if found and converted) A false optional implies the tag could was no found.
    /// @throws std::runtime_error - The value was not able to be converted.
    /// @version 2020-04-27/GGB - Function created.

    virtual std::optional<double> tagValueDouble(std::string const &section, std::string const &tagName)
    {
      return tagValueDouble(section + namespaceChar_ + tagName);
    }

    /// @brief Returns an uint16 tag value.
    /// @param[in] section: The section to search for the tag.
    /// @param[in] tagName: The name of the tag to find.
    /// @returns A std::optional containing the data (if found and converted) A false optional implies the tag could was no found.
    /// @throws std::runtime_error - The value was not able to be converted.
    /// @throws std::out_of_range - The value was too large for the type.
    /// @version 2020-04-27/GGB - Function created.

    virtual std::optional<std::uint16_t> tagValueUInt16(std::string const &section, std::string const &tagName)
    {
      return tagValueUInt16(section + namespaceChar_ + tagName);
    }

    /// @brief      Returns an uint32 tag value.
    /// @param[in]  section: The section to search for the tag.
    /// @param[in]  tagName: The name of the tag to find.
    /// @returns    A std::optional containing the data (if found and converted) A false optional implies the tag could was no found.
    /// @throws     std::runtime_error - The value was not able to be converted.
    /// @throws     std::out_of_range - The value was too large for the type.
    /// @version    2022-12-06/GGB - Function created.

    virtual std::optional<std::uint32_t> tagValueUInt32(std::string const &section, std::string const &tagName)
    {
      return CReaderCore::tagValueUInt32(section + namespaceChar_ + tagName);
    }

    /// @brief      Returns an uint64 tag value.
    /// @param[in]  section: The section to search for the tag.
    /// @param[in]  tagName: The name of the tag to find.
    /// @returns    A std::optional containing the data (if found and converted) A false optional implies the tag could was no found.
    /// @throws     std::runtime_error - The value was not able to be converted.
    /// @throws     std::out_of_range - The value was too large for the type.
    /// @version    2022-09-27/GGB - Function created.

    virtual std::optional<std::uint64_t> tagValueUInt64(std::string const &section, std::string const &tagName)
    {
      return tagValueUInt64(section + namespaceChar_ + tagName);
    }

    /// @brief Returns an int32 tag value.
    /// @param[in] section: The section to search for the tag.
    /// @param[in] tagName: The name of the tag to find.
    /// @returns A std::optional containing the data (if found and converted) A false optional implies the tag could was no found.
    /// @throws std::runtime_error - The value was not able to be converted.
    /// @throws std::out_of_range - The value was too large for the type.
    /// @version 2020-04-27/GGB - Function created.

    virtual std::optional<std::int32_t> tagValueInt32(std::string const &section, std::string const &tagName)
    {
      return tagValueInt32(section + namespaceChar_ + tagName);
    }

  protected:

    /// @brief      Reads  the entire file and caches the data. Any errors are output to the ostream.
    /// @returns    true if no errors occurred. false if errors occurred.

    virtual bool processParseFile(std::ostream &os = std::cout) noexcept override
    {
      bool rv = false;
      std::string szLine;
      std::string szSection;
      sectionContainer_t::iterator sectionIterator = std::get<0>(sectionContainer.emplace("", tagValueContainer_t()));

      try
      {

        std::ifstream ifs(filename_);

        if (!ifs.is_open())
        {
          os << GCL::translateFormat("Unable to open configuration file {}.", filename_.string());
        };

        while (!ifs.eof())
        {
          std::getline(ifs, szLine);
          GCL::trim(szLine);  // Drop of all whitespace

          if (!szLine.empty())
          {
            std::size_t indexStart, indexEnd;

              // Check if a comment, section or tag line

            if ((indexStart = szLine.find(commentChar_)) != std::string::npos)
            {
                // Comment in line, discard everything after the comment.

              szLine = szLine.substr(0, indexStart);
            };

            if ((indexStart = szLine.find(sectionOpenChar_)) != std::string::npos)
            {
                // Section line.

              indexEnd = szLine.find(sectionCloseChar_);

              szSection = szLine.substr(indexStart + sectionOpenChar_.size(), indexEnd -
                                        (indexStart + sectionOpenChar_.size()));
              sectionIterator = std::get<0>(sectionContainer.emplace(szSection, tagValueContainer_t()));
            }
            else
            {
                // tag line

              std::size_t tokenEnd;
              std::string tag, value;

              tokenEnd = szLine.find(seperatorChar_);
              if (tokenEnd != std::string::npos)
              {
                tag = szLine.substr(0, tokenEnd);
                GCL::trim(tag);

                value = szLine.substr(tokenEnd + seperatorChar_.size(), std::string::npos);
                GCL::trim(value);

                sectionIterator->second.emplace(std::move(tag), std::move(value));
              };
            };
          };
        };  // while loop

        if (ifs.eof())
        {
          readComplete_ = true;
        };

        ifs.close();
        rv = true;
      }
      catch(...) {}

      return rv;
    }

    /// @brief      Reads the configuration file until the tag value is found.
    /// @param[in]  sectionTagName: The section and tag separated by a namespace separator.
    /// @returns    Standard optional with the value if found. If the tag is not found then the optional has no value.
    /// @throws
    /// @version    2020-11-30/GGB - Debugging function.
    /// @version    2020-04-27/GGB - Function created.

    std::optional<std::string> readTag(std::string const &sectionTagName) const override
    {
      std::optional<std::string> returnValue;
      std::size_t lineNumber = 0;
      std::string szLine, szSection;
      std::size_t linesReadAhead = readAhead_;
      bool readAheadComplete = false;
      bool sectionFound = false, tagFound = false;
      sectionContainer_t::iterator sectionIterator;
      tagValueContainer_t::iterator tagIterator;
      std::string section, tagName;

      section = sectionTagName.substr(0, sectionTagName.find(namespaceChar_, 0));
      tagName = sectionTagName.substr(sectionTagName.find(namespaceChar_, 0) + 1, std::string::npos);

      GCL::trim(section);
      GCL::trim(tagName);

      if (fromText_)
      {
          // parseText() read everything: look it up without the file (or the logger).

        sectionIterator = sectionContainer.find(section);
        if (sectionIterator != sectionContainer.end())
        {
          tagIterator = sectionIterator->second.find(tagName);
          if (tagIterator != sectionIterator->second.end())
          {
            returnValue = tagIterator->second;
          }
        }
        return returnValue;
      }

      logger::TRACEMESSAGE("READERSECTIONS: Searching for section: " + section + " tag: " + tagName);

        // Has the section been loaded?

      sectionIterator = sectionContainer.find(section);
      if (sectionIterator != sectionContainer.end())
      {
          // Have already got the section in memory.

        tagIterator = sectionIterator->second.find(tagName);
        if (tagIterator != sectionIterator->second.end())
        {
            // Have already got the value in memory. If the tag has not been read then it does not exist in the file.

          returnValue = (tagIterator->second);
        };
      }
      else
      {

          // Section::Tag pair not found yet, read from the file. A tag before the first section goes into the section "".

        sectionIterator = std::get<0>(sectionContainer.emplace("", tagValueContainer_t()));

        std::ifstream ifs(filename_);

        if (!ifs.is_open())
        {
          RUNTIME_ERROR(GCL::translateFormat("Unable to open configuration file {}.", filename_.string()));
        };

          // Read through the already read lines quickly without any translation.

        while (lineNumber < lastLine_)
        {
          std::getline(ifs, szLine);
          lineNumber++;
        };

          // Now start reading sections and tags until we find the value we are looking for.

        while (!ifs.eof() && !readAheadComplete)
        {
          std::getline(ifs, szLine);

          GCL::trim(szLine);  // Drop of all whitespace

          lineNumber++;

          if (!szLine.empty())
          {
            std::size_t indexStart, indexEnd;

              // Check if a comment, section or tag line

            if ((indexStart = szLine.find(commentChar_)) != std::string::npos)
            {
                // Comment in line, discard everything after the comment.

              szLine = szLine.substr(0, indexStart);

              logger::TRACEMESSAGE("Line after removing comments: " + szLine);
            };

            if ((indexStart = szLine.find(sectionOpenChar_)) != std::string::npos)
            {
                // Section line.

              if (linesReadAhead == 0)
              {
                readAheadComplete = true;
              }
              else
              {
                indexEnd = szLine.find(sectionCloseChar_);

                szSection = szLine.substr(indexStart + sectionOpenChar_.size(), indexEnd -
                                          (indexStart + sectionOpenChar_.size()));

                logger::TRACEMESSAGE("Section Found: " + szSection);

                sectionIterator = std::get<0>(sectionContainer.emplace(szSection, tagValueContainer_t()));

                if (szSection == section)
                {
                  sectionFound = true;
                }
                else if (sectionFound)
                {
                  linesReadAhead --;
                }
              };
            }
            else
            {
                // tag line

              std::size_t tokenEnd;
              std::string tag, value;

              tokenEnd = szLine.find(seperatorChar_);
              if (tokenEnd != std::string::npos)
              {
                tag = szLine.substr(0, tokenEnd);
                GCL::trim(tag);

                value = szLine.substr(tokenEnd + seperatorChar_.size(), std::string::npos);
                GCL::trim(value);

                logger::TRACEMESSAGE("Tag identified: " + tag  + " value: " + value);

                if (sectionFound)
                {
                  if (tagFound)
                  {
                    if (linesReadAhead > 0)
                    {
                      linesReadAhead--;
                    };
                  }
                  else if (tag == tagName)
                  {
                    logger::TRACEMESSAGE("Tag Found");

                    tagFound = true;
                    returnValue = value;
                  };
                };

                sectionIterator->second.emplace(std::move(tag), std::move(value));
              };
            };
          };
        };  // while loop

        if (ifs.eof())
        {
          readComplete_ = true;
        };

        ifs.close();
      };  // end if

      return returnValue;
    }

  private:
    using tagValueContainer_t = std::unordered_map<std::string, std::string>;
    using sectionContainer_t = std::unordered_map<std::string, tagValueContainer_t>;

    std::string sectionOpenChar_;                 ///< The seperator character to use to open section declarations.
    std::string sectionCloseChar_;                ///< The seperator character to use to close section declarations.
    std::string namespaceChar_;                   ///< The seperator character to use to seperate namespace tag combinations.
    mutable sectionContainer_t sectionContainer;  ///< The container storing the section values and data.

    struct section_t
    {
      std::string name;
      std::size_t lineNumber;
      std::vector<std::pair<std::string, std::size_t>> tags;   ///< name, line
    };
    std::vector<section_t> order_;                ///< parseText(): the sections and tags in the order of the text.
    bool fromText_ = false;                       ///< parseText() was used: never read the file.

    CReaderSections(CReaderSections const &) = delete;
    CReaderSections(CReaderSections &&) = delete;
    CReaderSections &operator =(CReaderSections const &) = delete;


  };

} // namespace GCL

#endif // GCL_READERSECTIONS_HPP
