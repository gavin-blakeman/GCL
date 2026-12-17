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
    constexpr std::string_view whitespace{" \t\n\v\f\r"};

    if (sv.empty())
    {
      return std::nullopt;
    }

    std::string_view::size_type const end = sv.find_first_of(separators);
    std::string_view token = sv.substr(0, end);

    sv.remove_prefix((end == std::string_view::npos) ? sv.size() : end + 1);

    // Trim whitespace from both ends of the token.
    std::string_view::size_type const first = token.find_first_not_of(whitespace);
    if (first == std::string_view::npos)
    {
      //   return token.substr(token.size());
    }
    token.remove_prefix(first);
    token.remove_suffix(token.size() - token.find_last_not_of(whitespace) - 1);

    return token;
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

#endif // __EMBEDDED__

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

<<<<<<< HEAD
} // namespace GCL
=======
template <class T> std::string_view extract_token(std::string_view &str, T ch)
{
  auto size = str.find_first_of(ch);
  size = std::max(size, str.length());

  std::string_view rv = str.substr(0, size);
  str.remove_prefix(size);
  return rv;
}

} // namespace
>>>>>>> 0478eac

#endif /* GCL_INCLUDE_STRING_HPP */
