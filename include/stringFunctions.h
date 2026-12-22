//*********************************************************************************************************************************
//
// PROJECT:             General Class Library
// FILE:                string.hpp
// SUBSYSTEM:           String functions
// LANGUAGE:            C++23
// TARGET OS:           None.
// NAMESPACE:           GCL
// AUTHOR:              Gavin Blakeman (GGB)
// LICENSE:             GPLv2
//
//                      Copyright 2024-2026 Gavin Blakeman.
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
// OVERVIEW:            Functions for operating on strings.
//
// HISTORY:             2024-03-01 GGB - File Created
//*********************************************************************************************************************************/

#ifndef GCL_INCLUDE_STRING_HPP
#define GCL_INCLUDE_STRING_HPP

// Standard C++ library header files.
#include <locale>
#include <optional>
#include <string>
#include <string_view>

// GCL library header files
#include "include/concepts.hpp"

namespace GCL
{
  /// @brief The whitespace characters trim() and tokeniseString() remove (the "C" locale's isspace()).
  inline constexpr std::string_view whitespace{" \t\n\v\f\r"};

  /*! @brief      Removes leading and trailing whitespace.
   *  @param[in]  sv: The text to trim.
   *  @returns    The part of sv without leading and trailing whitespace (empty if sv is only whitespace). It refers to the
   *              caller's character data.
   */
  constexpr std::string_view trim(std::string_view sv) noexcept
  {
    std::string_view::size_type const first = sv.find_first_not_of(whitespace);

    if (first == std::string_view::npos)
    {
      return sv.substr(sv.size());
    }
    return sv.substr(first, sv.find_last_not_of(whitespace) - first + 1);
  }

  /*! @brief          Removes leading and trailing whitespace from a string, in place.
   *  @param[in,out]  str: The string to trim.
   */
  inline void trim(std::string &str)
  {
    std::string_view const t = trim(std::string_view{str});
    std::string::size_type const first = static_cast<std::string::size_type>(t.data() - str.data());

    str.erase(first + t.size());
    str.erase(0, first);
  }

  /*! @brief          Converts a string to upper case, in place ("C" locale: only a - z are changed).
   *  @param[in,out]  str: The string to convert.
   */
  inline void toUpper(std::string &str) noexcept
  {
    for (char &c : str)
    {
      if ((c >= 'a') && (c <= 'z'))
      {
        c = static_cast<char>(c - 'a' + 'A');
      }
    }
  }

  /*! @brief          Tokenises a string one token at a time.
   *  @details        Each call returns the text up to the first separator and removes that text, and the separator, from
   *                  the front of sv. Repeated calls therefore walk through the string without a separate position variable.
   *                  Behaviour matches tokeniseString(O &, ...): tokens are trimmed of leading and trailing whitespace,
   *                  consecutive separators give empty tokens, and a trailing separator does not give a final empty token.
   *  @param[in,out]  sv: The text still to be tokenised. Advanced past the returned token and its separator.
   *  @param[in]      separators: The characters that separate tokens.
   *  @returns        The next token, or std::nullopt when sv is empty.
   *  @note           1. sv must be an lvalue string_view: a std::string, or anything else convertible to string_view, is
   *                     converted once by the caller (std::string_view rest{str};) and rest is then passed on each call.
   *                  2. The token refers to the caller's character data. The underlying string must outlive the token.
   */
  constexpr std::optional<std::string_view> tokeniseString(std::string_view &sv, std::string_view separators = " .,;:") noexcept
  {
    if (sv.empty())
    {
      return std::nullopt;
    }

    std::string_view::size_type const end = sv.find_first_of(separators);
    std::string_view const token = sv.substr(0, end);

    sv.remove_prefix((end == std::string_view::npos) ? sv.size() : end + 1);
    return trim(token);
  }

  /*! @brief      Tokenises a string using the token separator passed.
   *  @param[out] op: The output collection to receive the tokenised strings.
   *  @param[in]  str: The string to tokenise.
   *  @param[in]  separators: The separators to use for tokenising the string.
   */
  template <typename O>
    requires HasPushBack<O, std::string>
  void tokeniseString(O &op, std::string const &str, std::string const &seperators = " .,;:")
  {
    std::string_view sv{str};

    while (auto const token = tokeniseString(sv, seperators))
    {
      op.push_back(std::string{*token});
    }
  }

  template <typename C> std::string expandTokens(C const &tokens, std::string const &seperator = ";")
  {
    std::string rv;
    bool first = true;

    for (auto const &t : tokens)
    {
      if (!first)
      {
        rv += seperator + " ";
      }
      else
      {
        first = false;
      }
      rv += t;
    }

    return rv;
  }

  /*! @brief      Cleans a potential decimal number prior to conversion to a numeric value.
   *  @param[in]  str: The string to clean.
   *  @returns    The cleaned string. (Only contains a decimal point)
   *  @throws     SIGNAL(1) - If the number is malformed.
   *  @note       The string will be converted to the current locale.
   */
  void cleanDecimal(std::string &str);

  /*! @brief          Extracts the text up to the first of the characters ch, and removes it and that character from str.
   *  @param[in,out]  str: The text. Advanced past the token and its delimiter (to the end if there is no delimiter).
   *  @param[in]      ch: The delimiter characters (anything std::string_view::find_first_of() accepts: a char, a
   *                  string_view or a C string).
   *  @returns        The token (not trimmed). It refers to the caller's character data.
   */
  template <class T> constexpr std::string_view extract_token(std::string_view &str, T ch) noexcept
  {
    std::string_view::size_type const end = str.find_first_of(ch);
    std::string_view const rv = str.substr(0, end);

    str.remove_prefix((end == std::string_view::npos) ? str.size() : end + 1);
    return rv;
  }

} // namespace GCL

#endif /* GCL_INCLUDE_STRING_HPP */
