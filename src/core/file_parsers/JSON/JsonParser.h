#pragma once

#include <iostream>
#include <fstream> 
#include <concepts>
#include <span>

#include "core/Types/Types.h"

namespace patronus::file_parser
{

  //  JSON reference is RFC 8259: https://www.rfc-editor.org/rfc/rfc8259.html
  //
  //  JSON Rules:
  //  - A JSON text is exactly 1 value, optionally surrounded by whitespace.
  //  - A value is one of: Object, array, number, string, true, false or null.
  //  - Encoding:          UTF-8
  //  - Whitespaces:       Space, tab, LF and CR only.
  //                       Only allowed around { } [ ] : , and around the root value. 
  //                       Never inside a number or inside true/false/null.
  //  - Objects:           Object member = key_string ':' value.
  //                       An empty object {} is valid.
  //                       No trailing comma: {"key": 1,} is invalid. 
  //                       Member keys are always double-quoted strings: "key"
  //                       Member keys should be unique; unspecified behaviour with duplicates.
  //                       Member ordering has no meaning.
  //  - Arrays:            An array object [] is valid.
  //                       No trailing comma: [1,] is invalid. 
  //                       Values may have mixed type: [1, null, "s"].
  //  - Strings:           '"', '\' and control characters U+0000..U+001F inside a string are invalid, they must be escaped.
  //                       Valid escapes, and only these: \", \\, \/, \b, \f, \n, \r, \t, \uXXXX.
  //                       \uXXXX: must exactly be 4 hex digits, upper or lower case.
  //                       To escape code points above U+FFFF use a UTF-16 surrogate pair.
  //                       A lone surrogate (\uDEAD) matches the grammar, but behaviour is unpredictable.
  //  - Numbers:           -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
  //                       In other words: no leading '+', no leading zeros, no ".5" or "1.", no hex, no NaN/Infinity.
  //  - Boolean & null:    Lowercase only. "True" and "NULL" are invalid.
  //
  //  JSON core data types:
  //  - Object)  { "key": value, ... }
  //  - Array)   [ value,  ... ]
  //  - String)  "..."
  //  - Number)  123, -4.5, 1e10, -4E3
  //  - Boolean) true / false
  //  - Null)    null
  //
  //  Examples:
  //    - Json file defining one object:
  //
  //      {
  //        "name": "JSON Reader",
  //        "age": null,
  //        "is_finished": false,
  //        "version": ["1", "265", "101"],
  //        "cpp_version": 20
  //      }
  //
  //    - Json file defining one object in an array:
  //
  //      [
  //        {
  //          "name": "JSON Reader",
  //          "age": null,
  //          "is_finished": false,
  //          "version": ["1", "265", "101"],
  //          "cpp_version": 20
  //        }
  //      ]
  //

  //  Our implementation choices:
  // - Root value:            any value
  // - Max nesting depth:     64
  // - Max text size:         none
  // - Duplicate keys:        handler specified
  // - Integers beyond int64: error
  // - Doubles out of range:  error (includes underflow: 1e-400)
  // - Invalid UTF-8:         not validated, passed as-is
  // - Surrogates:            not validated, each \uXXXX is converted separatly to UTF-8 (pairs are not yet combined).
  // - Leading BOM:           skip

  /*enum class WhiteSpace : unsigned char
  {
    kNewLine        = '\n',
    kTab            = '\t',
    kSpace          = ' ',
    kCarriageReturn = '\r'
  };*/

  namespace white_space
  {
    inline constexpr char kNewLine{'\n'};
    inline constexpr char kTab{'\t'};
    inline constexpr char kSpace{' '};
    inline constexpr char kCarriageReturn{'\r'};
  }

  [[nodiscard]] inline constexpr bool IsWhiteSpace(unsigned char c) noexcept 
  { 
    return c == white_space::kNewLine || c == white_space::kTab || c == white_space::kSpace || c == white_space::kCarriageReturn;
  }

  [[nodiscard]] inline constexpr bool IsDigit(unsigned char c) noexcept 
  {
    return static_cast<uint8>(c - '0') < 10u;
  }

  [[nodiscard]] inline constexpr bool IsHexadecimal(unsigned char c) noexcept 
  {
    return IsDigit(c) || static_cast<uint8>((c | 0x20) - 'a') < 6u;
  }

  // The predicate function needs to return a boolean.
  template <typename Predicate, typename Iterator>
  concept PredicateFunction = requires(Predicate p, Iterator& it)
  {
    { p(*it) } noexcept -> std::same_as<bool>;
  };

  // Return:
  // - true:  found usable data
  // - false: found no usable data
  template <typename Iterator, PredicateFunction<Iterator> Predicate>
  inline bool SkipUnusedData(Iterator& begin, Iterator end, Predicate is_unused_data) noexcept
  {
    while (begin != end && is_unused_data(*begin))
      ++begin;

    return begin != end;
  }

  /*enum class JsonDataIndicator : unsigned char
  {
    kObjectBegin   = '{',
    kObjectEnd     = '}',
    kPairDivider   = ':',
    kNewElement    = ',',
    kArrayBegin    = '[',
    kArrayEnd      = ']',
    kString        = '"',
    kTrueBegin     = 't',
    kFalseBegin    = 'f',
    kNullBegin     = 'n',
    
    kFloat         = '.',
    kLowerExponent = 'e',
    kUpperExponent = 'E'
  };*/

  /*enum class JsonEscape : unsigned char
  {
    kQuotation      = '"',
    kBackslash      = '\\',
    kSlash          = '/',
    kBackspace      = 'b',
    kFormFeed       = 'f',
    kNewLine        = 'n',
    kCarriageReturn = 'r',
    kTab            = 't',
    kHexadecimal    = 'u'
  };*/

  enum class JsonError : uint8
  {
    kNone = 0u,//
    kUnexpectedChar, //
    kUnexpectedEnd, //
    kUnterminatedString,//
    kInvalidEscape, //
    kInvalidNumber, //
    kInvalidCodePoint, //
    kDepthLimitExceeded,//
    kAbortedByHandler,//
    kUnknownError
  };

  [[nodiscard]] inline constexpr bool Failed(JsonError error) noexcept 
  { 
    return error != JsonError::kNone;
  }

  struct JsonParseResult
  {
    JsonError error{JsonError::kNone};
    uint32    line{1u};
    uint32    column{1u};
  };

  // Force every handler to support each JSON core data type.
  template <typename Handler>
  concept JsonHandler = requires(Handler& handler, StringView text, int64 integer, double number, bool boolean)
  {
    { handler.OnObjectBegin() }    -> std::same_as<bool>;
    { handler.OnObjectEnd() }      -> std::same_as<bool>;
    { handler.OnArrayBegin() }     -> std::same_as<bool>;
    { handler.OnArrayEnd() }       -> std::same_as<bool>;
    { handler.OnKey(text) }        -> std::same_as<bool>;
    { handler.OnString(text) }     -> std::same_as<bool>;
    { handler.OnInteger(integer) } -> std::same_as<bool>;
    { handler.OnNumber(number) }   -> std::same_as<bool>;
    { handler.OnBool(boolean) }    -> std::same_as<bool>;
    { handler.OnNull() }           -> std::same_as<bool>;
  };

  template <JsonHandler Handler> //
  //JsonParseResult ParseJson(StringView json_file, Handler& handler);
  JsonParseResult ParseJson(std::span<char> json_file, Handler& handler);

} // namespace patronus::file_parser

#include "JsonParser.inl"