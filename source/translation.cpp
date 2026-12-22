//*********************************************************************************************************************************
//
// PROJECT:             General Class Library
// FILE:                translation.cpp
// SUBSYSTEM:           Translation of messages
// LANGUAGE:            C++23
// TARGET OS:           None.
// NAMESPACE:           GCL
// AUTHOR:              Gavin Blakeman (GGB)
// LICENSE:             GPLv2
//
//                      Copyright 2026 Gavin Blakeman.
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
// OVERVIEW:            GNU gettext .mo catalogues, read without libintl. The .mo format (GNU gettext manual, "The Format of
//                      GNU MO Files"):
//                        0   magic 0x950412de (in the file's byte order)
//                        4   revision (major << 16 | minor; major 0 or 1)
//                        8   N, the number of strings
//                        12  O, the offset of the table of original strings
//                        16  T, the offset of the table of translations
//                        20  S, H: the size and offset of the hash table (not used here: the entries are sorted and
//                            searched instead)
//                      Each table entry is a length (without the terminating NUL) and an offset. Revision 1 may add
//                      system dependent strings after these tables: they are ignored.
//
// HISTORY:             2026-12-22 GGB - File Created
//*********************************************************************************************************************************/

#include "include/translation.h"

// Standard C++ library header files
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace GCL
{
  namespace
  {
    constexpr std::uint32_t MO_MAGIC = 0x950412DE;
    constexpr std::uint32_t MO_MAGIC_SWAPPED = 0xDE120495;
    constexpr std::size_t MO_HEADER_SIZE = 28;
    constexpr char CONTEXT_SEPARATOR = '\x04';

    std::uint32_t readU32(std::vector<char> const &image, std::size_t offset, bool swapped) noexcept
    {
      auto const b = [&](std::size_t i) { return static_cast<std::uint32_t>(static_cast<unsigned char>(image[offset + i])); };

      return swapped ? ((b(0) << 24) | (b(1) << 16) | (b(2) << 8) | b(3))
                     : (b(0) | (b(1) << 8) | (b(2) << 16) | (b(3) << 24));
    }

    std::string lowerCase(std::string_view sv)
    {
      std::string rv{sv};

      for (char &c : rv)
      {
        if ((c >= 'A') && (c <= 'Z'))
        {
          c = static_cast<char>(c - 'A' + 'a');
        }
      }
      return rv;
    }

    /// @brief  true if the header names no character set, or UTF-8 or ASCII.
    bool charsetSupported(std::string_view header)
    {
      constexpr std::string_view key{"charset="};
      std::string_view::size_type const at = header.find(key);

      if (at == std::string_view::npos)
      {
        return true;
      }

      std::string_view value = header.substr(at + key.size());

      value = value.substr(0, value.find_first_of(" \t\r\n;"));

      std::string const charset = lowerCase(value);

      return (charset == "utf-8") || (charset == "utf8") || (charset == "ascii") || (charset == "us-ascii");
    }

    /// @brief  The active catalogue. A function-local static, so that it is ready for translate() calls made while
    ///         other static objects are constructed.
    struct active_t
    {
      std::mutex mutex;
      std::shared_ptr<CMessageCatalogue const> catalogue;
    };

    active_t &active()
    {
      static active_t a;
      return a;
    }

    std::shared_ptr<CMessageCatalogue const> current()
    {
      active_t &a = active();
      std::lock_guard<std::mutex> const lock(a.mutex);

      return a.catalogue;
    }

    void makeActive(CMessageCatalogue &&catalogue)
    {
      auto next = std::make_shared<CMessageCatalogue const>(std::move(catalogue));
      active_t &a = active();
      std::lock_guard<std::mutex> const lock(a.mutex);

      a.catalogue = std::move(next);
    }

    /// @brief  The language part of a locale name: de_DE.UTF-8@euro -> de_DE; C and POSIX -> empty.
    std::string normalise(std::string_view name)
    {
      name = name.substr(0, name.find_first_of(".@"));
      if ((name == "C") || (name == "POSIX"))
      {
        return {};
      }
      return std::string{name};
    }

    std::string environment(char const *name)
    {
#if defined(_MSC_VER)
      char *value = nullptr;
      std::size_t size = 0;
      std::string rv;

      if ((_dupenv_s(&value, &size, name) == 0) && (value != nullptr))
      {
        rv = value;
      }
      std::free(value);
      return rv;
#else
      char const *value = std::getenv(name);

      return (value == nullptr) ? std::string{} : std::string{value};
#endif
    }
  } // namespace

  //********************************************************************************************************************************
  // CMessageCatalogue
  //********************************************************************************************************************************

  std::optional<CMessageCatalogue> CMessageCatalogue::parse(std::vector<char> image)
  {
    if (image.size() < MO_HEADER_SIZE)
    {
      return std::nullopt;
    }

    bool swapped;

    switch (readU32(image, 0, false))
    {
      case MO_MAGIC:
      {
        swapped = false;
        break;
      }
      case MO_MAGIC_SWAPPED:
      {
        swapped = true;
        break;
      }
      default:
      {
        return std::nullopt;
      }
    }

    if ((readU32(image, 4, swapped) >> 16) > 1)
    {
      return std::nullopt;
    }

    std::uint64_t const count = readU32(image, 8, swapped);
    std::uint64_t const originals = readU32(image, 12, swapped);
    std::uint64_t const translations = readU32(image, 16, swapped);

    if ((originals + count * 8 > image.size()) || (translations + count * 8 > image.size()))
    {
      return std::nullopt;
    }

    // The string at a table entry, up to its first NUL. std::nullopt if it lies outside the image.
    auto const stringAt = [&](std::uint64_t table, std::uint64_t index) -> std::optional<string_t>
    {
      std::uint64_t const length = readU32(image, static_cast<std::size_t>(table + index * 8), swapped);
      std::uint64_t const offset = readU32(image, static_cast<std::size_t>(table + index * 8 + 4), swapped);

      if (offset + length > image.size())
      {
        return std::nullopt;
      }

      std::string_view const s{image.data() + offset, static_cast<std::size_t>(length)};

      return string_t{static_cast<std::uint32_t>(offset), static_cast<std::uint32_t>(s.substr(0, s.find('\0')).size())};
    };

    CMessageCatalogue catalogue;

    catalogue.entries_.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t i = 0; i != count; ++i)
    {
      std::optional<string_t> const original = stringAt(originals, i);
      std::optional<string_t> const translation = stringAt(translations, i);

      if (!original || !translation)
      {
        return std::nullopt;
      }
      if (original->length == 0)
      {
        catalogue.header_ = *translation;
      }
      else
      {
        catalogue.entries_.push_back({*original, *translation});
      }
    }

    catalogue.image_ = std::move(image);
    if (!charsetSupported(catalogue.header()))
    {
      return std::nullopt;
    }

    std::ranges::sort(catalogue.entries_,
                      [&catalogue](entry_t const &a, entry_t const &b) { return catalogue.view(a.original) < catalogue.view(b.original); });

    return catalogue;
  }

  std::optional<CMessageCatalogue> CMessageCatalogue::load(std::filesystem::path const &file)
  {
    std::ifstream ifs(file, std::ios::binary);

    if (!ifs.is_open())
    {
      return std::nullopt;
    }

    std::vector<char> image{std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>()};

    if (ifs.bad())
    {
      return std::nullopt;
    }
    return parse(std::move(image));
  }

  std::optional<std::string_view> CMessageCatalogue::find(std::string_view msgid) const
  {
    if (msgid.empty())
    {
      return std::nullopt;
    }

    auto const it = std::ranges::lower_bound(entries_, msgid, std::less<>{}, [this](entry_t const &e) { return view(e.original); });

    if ((it == entries_.end()) || (view(it->original) != msgid) || (it->translation.length == 0))
    {
      return std::nullopt;
    }
    return view(it->translation);
  }

  std::optional<std::string_view> CMessageCatalogue::find(std::string_view context, std::string_view msgid) const
  {
    std::string key;

    key.reserve(context.size() + 1 + msgid.size());
    key.append(context).push_back(CONTEXT_SEPARATOR);
    key.append(msgid);
    return find(key);
  }

  std::string_view CMessageCatalogue::header() const noexcept
  {
    return view(header_);
  }

  //********************************************************************************************************************************
  // The active catalogue
  //********************************************************************************************************************************

  bool loadTranslations(std::filesystem::path const &file)
  {
    std::optional<CMessageCatalogue> catalogue = CMessageCatalogue::load(file);

    if (!catalogue)
    {
      return false;
    }
    makeActive(std::move(*catalogue));
    return true;
  }

  bool loadTranslations(std::filesystem::path const &directory, std::string_view domain, std::string_view language)
  {
    if (language.empty())
    {
      return false;
    }

    std::filesystem::path const file = std::filesystem::path{"LC_MESSAGES"} / (std::string{domain} + ".mo");

    if (loadTranslations(directory / std::string{language} / file))
    {
      return true;
    }

    std::string_view::size_type const territory = language.find('_');

    return (territory != std::string_view::npos) && loadTranslations(directory / std::string{language.substr(0, territory)} / file);
  }

  void clearTranslations() noexcept
  {
    active_t &a = active();
    std::lock_guard<std::mutex> const lock(a.mutex);

    a.catalogue.reset();
  }

  std::string translate(std::string_view msgid)
  {
    std::shared_ptr<CMessageCatalogue const> const catalogue = current();

    if (catalogue)
    {
      if (std::optional<std::string_view> const t = catalogue->find(msgid))
      {
        return std::string{*t};
      }
    }
    return std::string{msgid};
  }

  std::string translate(std::string_view context, std::string_view msgid)
  {
    std::shared_ptr<CMessageCatalogue const> const catalogue = current();

    if (catalogue)
    {
      if (std::optional<std::string_view> const t = catalogue->find(context, msgid))
      {
        return std::string{*t};
      }
    }
    return std::string{msgid};
  }

  std::string userLanguage()
  {
    std::string locale;

    for (char const *name : {"LC_ALL", "LC_MESSAGES", "LANG"})
    {
      locale = environment(name);
      if (!locale.empty())
      {
        break;
      }
    }

    std::string language;

    if (locale.empty() || !normalise(locale).empty())   // as gettext: LANGUAGE is ignored when the locale is C / POSIX
    {
      language = environment("LANGUAGE");
      language = language.substr(0, language.find(':'));
    }
    if (language.empty())
    {
      language = locale;
    }

#if defined(_WIN32)
    if (language.empty())
    {
      wchar_t name[LOCALE_NAME_MAX_LENGTH];

      if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH) > 0)
      {
        for (wchar_t const *p = name; *p != L'\0'; ++p)
        {
          language.push_back((*p == L'-') ? '_' : static_cast<char>(*p));   // locale names are ASCII
        }
      }
    }
#endif

    return normalise(language);
  }

} // namespace GCL
