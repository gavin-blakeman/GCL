//*********************************************************************************************************************************
//
// PROJECT:             General Class Library
// FILE:                translation.h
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
// OVERVIEW:            Message translation with GNU gettext catalogues (.po source files compiled to .mo by msgfmt), read by
//                      GCL itself: no libintl, Boost.Locale or other library, so it works the same on Linux, Windows and
//                      macOS.
//
//                      Marking messages: translate("text"), translate("context", "text") and
//                      translateFormat("text {}", args...). Extract them with
//                        xgettext --keyword=translate:1 --keyword=translate:1c,2 --keyword=translateFormat:1 ...
//                      (add --keyword=_ when GCL_TRANSLATE_UNDERSCORE is used). translateFormat's text is a std::format
//                      string: the translation must keep the same replacement fields, or std::format_error is thrown.
//
//                      Until a catalogue is loaded (or when a message has no translation) the text is returned unchanged.
//                      Catalogues must be UTF-8 (or ASCII). Plural forms are not supported yet: a plural entry gives its
//                      singular form.
//
// HISTORY:             2026-12-22 GGB - File Created
//*********************************************************************************************************************************/

#ifndef GCL_TRANSLATION_H
#define GCL_TRANSLATION_H

// Standard C++ library header files
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GCL
{
  /// @brief A GNU gettext message catalogue (.mo file, either byte order, revision 0 or 1).
  class CMessageCatalogue
  {
  public:
    /*! @brief      Parses a .mo file image.
     *  @param[in]  image: The whole file.
     *  @returns    The catalogue, or std::nullopt if the image is not a valid .mo file, or names a character set other
     *              than UTF-8 or ASCII.
     */
    static std::optional<CMessageCatalogue> parse(std::vector<char> image);

    /*! @brief      Reads and parses a .mo file.
     *  @param[in]  file: The file.
     *  @returns    The catalogue, or std::nullopt if the file cannot be read or is not valid.
     */
    static std::optional<CMessageCatalogue> load(std::filesystem::path const &file);

    /*! @brief      Looks up a message.
     *  @param[in]  msgid: The original text.
     *  @returns    The translation, or std::nullopt if there is none (or it is empty). It refers to the catalogue.
     */
    std::optional<std::string_view> find(std::string_view msgid) const;

    /*! @brief      Looks up a message with a context (msgctxt).
     *  @param[in]  context: The context.
     *  @param[in]  msgid: The original text.
     *  @returns    The translation, or std::nullopt if there is none (or it is empty). It refers to the catalogue.
     */
    std::optional<std::string_view> find(std::string_view context, std::string_view msgid) const;

    /// @brief  The catalogue's header entry (the translation of the empty msgid), empty if there is none.
    std::string_view header() const noexcept;

    /// @brief  The number of messages (the header entry is not counted).
    std::size_t size() const noexcept { return entries_.size(); }

  private:
    struct string_t
    {
      std::uint32_t offset;
      std::uint32_t length;
    };
    struct entry_t
    {
      string_t original;      ///< up to the first NUL (a plural entry's msgid_plural is not part of the key)
      string_t translation;   ///< up to the first NUL (a plural entry's singular form)
    };

    std::vector<char> image_;
    std::vector<entry_t> entries_;   ///< sorted by original
    string_t header_{0, 0};

    CMessageCatalogue() = default;

    std::string_view view(string_t s) const noexcept { return std::string_view{image_.data() + s.offset, s.length}; }
  };

  /*! @brief      Loads a catalogue file and makes it the active catalogue for translate().
   *  @param[in]  file: The .mo file.
   *  @returns    true if it was loaded. false: the file could not be read or is not valid (the active catalogue is
   *              unchanged).
   */
  bool loadTranslations(std::filesystem::path const &file);

  /*! @brief      Loads the catalogue for a language from the usual gettext layout and makes it the active catalogue.
   *  @details    Tries directory/<language>/LC_MESSAGES/<domain>.mo, then the language without its territory (de_DE -> de).
   *  @param[in]  directory: The directory that holds one directory per language.
   *  @param[in]  domain: The catalogue's name (the .mo file name without extension).
   *  @param[in]  language: The language, as userLanguage() gives it ("de_DE", "fr").
   *  @returns    true if a catalogue was loaded. false: none was found or valid (the active catalogue is unchanged).
   */
  bool loadTranslations(std::filesystem::path const &directory, std::string_view domain, std::string_view language);

  /// @brief  Removes the active catalogue: translate() returns the text unchanged.
  void clearTranslations() noexcept;

  /*! @brief      Translates a message with the active catalogue.
   *  @param[in]  msgid: The original (English) text.
   *  @returns    The translation, or msgid if there is none.
   *  @note       Safe to call from several threads, and while a catalogue is loaded or cleared.
   */
  std::string translate(std::string_view msgid);

  /*! @brief      Translates a message that has a context (msgctxt) with the active catalogue.
   *  @param[in]  context: The context.
   *  @param[in]  msgid: The original (English) text.
   *  @returns    The translation, or msgid if there is none.
   */
  std::string translate(std::string_view context, std::string_view msgid);

  /*! @brief      Translates a std::format string, then formats it.
   *  @param[in]  fmt: The original (English) format string.
   *  @param[in]  args: The arguments.
   *  @returns    The formatted translation (or the formatted original if there is no translation).
   *  @throws     std::format_error if the format string (or its translation) does not match the arguments.
   */
  template <typename... Args>
  std::string translateFormat(std::string_view fmt, Args const &...args)
  {
    return std::vformat(translate(fmt), std::make_format_args(args...));
  }

  /*! @brief      The user's language for messages, in the form gettext uses for catalogue directories.
   *  @details    From the environment, as gettext does: the first entry of LANGUAGE, else LC_ALL, else LC_MESSAGES, else
   *              LANG; LANGUAGE is ignored when the locale (LC_ALL, LC_MESSAGES, LANG) is C or POSIX. On Windows, if none
   *              is set, the user's default locale (en-AU becomes en_AU). The character set and modifier are removed
   *              (de_DE.UTF-8@euro becomes de_DE).
   *  @returns    The language, or an empty string for the C / POSIX locale or if it is not known.
   */
  std::string userLanguage();

} // namespace GCL

#if defined(GCL_TRANSLATE_UNDERSCORE) && !defined(_)
/// @brief  The usual gettext marker, defined only on request (_ is a common identifier).
#define _(msgid) ::GCL::translate(msgid)
#endif

#endif // GCL_TRANSLATION_H
