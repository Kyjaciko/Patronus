#include "core/file_parsers/JSON/JsonParser.h"
#include "core/file_parsers/Encoding.h"
#include "core/Types/TypeConversion.h"

#include <cctype>
#include <cassert>

namespace patronus::file_parser
{
  
  namespace internal
  {

    namespace json_data_indicator
    {

      inline constexpr char kObjectBegin{'{'};
      inline constexpr char kObjectEnd{'}'};
      inline constexpr char kPairDivider{':'};
      inline constexpr char kNewElement{','};
      inline constexpr char kArrayBegin{'['};
      inline constexpr char kArrayEnd{']'};
      inline constexpr char kString{'"'};
      inline constexpr char kTrueBegin{'t'};
      inline constexpr char kFalseBegin{'f'};
      inline constexpr char kNullBegin{'n'};

      inline constexpr char kFloat{'.'};
      inline constexpr char kLowerExponent{'e'};
      inline constexpr char kUpperExponent{'E'};

    } // namespace json_data_indicator

    namespace json_escape
    {

      inline constexpr char kQuotation{'"'};
      inline constexpr char kBackslash{'\\'};
      inline constexpr char kSlash{'/'};
      inline constexpr char kBackspace{'b'};
      inline constexpr char kFormFeed{'f'};
      inline constexpr char kNewLine{'n'};
      inline constexpr char kCarriageReturn{'r'};
      inline constexpr char kTab{'t'};
      inline constexpr char kHexadecimal{'u'};

    } // namespace json_escape

    namespace code_point
    {

      inline constexpr char kBackspace{'\b'};
      inline constexpr char kFormFeed{'\f'};

    } // namespace code_point

    inline constexpr uint8 kHexMaxLength{4u};
    inline constexpr uint8 kMaxDepth{64u};    // Millions of nested objects can cause stack overflow, so limit the maximum amount of nestings.

    inline constexpr StringView kTrueLiteral{"true"};
    inline constexpr StringView kFalseLiteral{"false"};
    inline constexpr StringView kNullLiteral{"null"};

    struct JsonCursor
    {
      char*       it{};
      char* const begin{};
      char* const end{};
      uint8       depth{};
      JsonError   error{};
    };

    inline bool Fail(JsonCursor& cursor, const JsonError error) noexcept
    {
      assert(!Failed(cursor.error)); // Only save first error.
      cursor.error = error;
      return false;
    }

    inline JsonParseResult Error(const JsonCursor& cursor) noexcept
    {
      if (!Failed(cursor.error))
        return {};

      JsonParseResult result {
        .error = cursor.error
      };

      // Only iterates when an error occurs so the extra iteration is fine for performance.
      for (const char* c = cursor.begin; c != cursor.it; ++c)
      {
        if (*c == white_space::kNewLine)
        {
          ++result.line;
          result.column = 1u;
        }
        else if (*c != white_space::kCarriageReturn)
        {
          ++result.column; // Count tab as 1 column.
        }
      }

      return result;
    }

    // Checks if the next value is valid and matches the specified character.
    inline bool Peek(const JsonCursor& cursor, const char c) noexcept
    {
      return cursor.it != cursor.end && *cursor.it == c;
    }

    // Checks if the next value is valid and matches the specified character.
    // If both conditions are met, the iterator advances to the next value.
    inline bool Consume(JsonCursor& cursor, const char c) noexcept
    {
      if (!Peek(cursor, c))
        return false;

      ++cursor.it;
      return true;
    }

    inline bool Call(JsonCursor& cursor, const bool handler_ok) noexcept
    {
      return handler_ok || Fail(cursor, JsonError::kAbortedByHandler);
    }

    // BOM indicates UTF-8 using the signature: EF BB BF.
    inline void ConsumeBom(char*& it, const char* const end) noexcept 
    {
      constexpr uint8 utf8_signature[] = {0xEF, 0xBB, 0xBF};
      constexpr usize signature_length = sizeof(utf8_signature) / sizeof(*utf8_signature);

      if (end - it < signature_length)
        return;

      for (usize i = 0u; i < signature_length; ++i)
      {
        if (static_cast<uint8>(it[i]) == utf8_signature[i])
          continue;
          
        return;
      }

      it += signature_length;
    }

    // Function assumes the iterator is still pointing at the beginning of the hexadecimal: 'u'.
    inline bool DecodeUnicodeEscape(JsonCursor& cursor, char*& write) noexcept
    {
      uint32 hex{};
      for (size i = 0; i < kHexMaxLength; ++i)
      {
        ++cursor.it;
        if (cursor.it == cursor.end)
          return Fail(cursor, JsonError::kInvalidEscape);
        
        const char c = *cursor.it;
        if (!IsHexadecimal(c))
          return Fail(cursor, JsonError::kInvalidCodePoint);

        hex = (hex << 4u) | ((c & 0x0F) + 9u * (c >> 6u));
      }

      char utf8_encoded[4];
      const uint32 byte_count = encoding::utf8::EncodeCodePoint(hex, utf8_encoded);
      if (byte_count == 0u)
        return Fail(cursor, JsonError::kInvalidCodePoint);

      for (size i = 0; i < byte_count; ++i)
        *write++ = utf8_encoded[i];

      return true;
    }

    // Function assumes the iterator is still pointing at the beginning of the escape sequence: '\'.
    inline bool DecodeEscapeSequence(JsonCursor& cursor, char*& write) noexcept
    {
      if (++cursor.it == cursor.end)
        return Fail(cursor, JsonError::kUnterminatedString);

      switch (*cursor.it)
      {
      case json_escape::kQuotation:
      case json_escape::kBackslash:
      case json_escape::kSlash:
        *write++ = *cursor.it;
        break;

      case json_escape::kBackspace:
        *write++ = code_point::kBackspace;
        break;

      case json_escape::kFormFeed:
        *write++ = code_point::kFormFeed;
        break;

      case json_escape::kNewLine:
        *write++ = white_space::kNewLine;
        break;

      case json_escape::kCarriageReturn:
        *write++ = white_space::kCarriageReturn;
        break;

      case json_escape::kTab:
        *write++ = white_space::kTab;
        break;

      case json_escape::kHexadecimal:
        // TODO: account for surrogate pairs.
        if(!DecodeUnicodeEscape(cursor, write))
          return false;

        break;      
      
      default:
        return Fail(cursor, JsonError::kInvalidEscape);
      }

      return true;
    }

    inline bool IsValidDigit(const JsonCursor& cursor) noexcept
    {
      return cursor.it != cursor.end && IsDigit(*cursor.it); 
    }

    inline void IterateValidDigits(JsonCursor& cursor)
    {
      while (IsValidDigit(cursor))
        ++cursor.it;
    }

    inline bool MatchLiteral(JsonCursor& cursor, const StringView literal)
    {
      for (const char expected : literal)
      {
        if (Consume(cursor, expected))
          continue;

        return cursor.it == cursor.end ? Fail(cursor, JsonError::kUnexpectedEnd) : Fail(cursor, JsonError::kUnexpectedChar);
      }

      return true;
    }

    template <JsonHandler Handler>
    bool ParseValue(JsonCursor& cursor, Handler& handler)
    {
      if (cursor.it == cursor.end)
        return Fail(cursor, JsonError::kUnexpectedEnd);
      
      switch(*cursor.it)
      {
      case json_data_indicator::kObjectBegin:
        return ParseObject(cursor, handler);

      case json_data_indicator::kArrayBegin:
        return ParseArray(cursor, handler);

      case json_data_indicator::kString:
        return ParseString(cursor, handler);

      case json_data_indicator::kTrueBegin:
        return ParseLiteral(cursor, handler);

      case json_data_indicator::kFalseBegin:
        return ParseLiteral(cursor, handler);

      case json_data_indicator::kNullBegin:
        return ParseLiteral(cursor, handler);

      default:
        return ParseNumber(cursor, handler);
      }
    }

    template <JsonHandler Handler>
    bool ParseObject(JsonCursor& cursor, Handler& handler) noexcept
    {
      ++cursor.depth;
      if (cursor.depth > kMaxDepth)
        return Fail(cursor, JsonError::kDepthLimitExceeded);

      ++cursor.it; // Point to the character right after '{'.
      if (!Call(cursor, handler.OnObjectBegin()))
        return false;

      if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
        return Fail(cursor, JsonError::kUnexpectedEnd);

      // Check if the object is empty.
      if (Consume(cursor, json_data_indicator::kObjectEnd))
        return Call(cursor, handler.OnObjectEnd());

      while (true)
      {
        StringView key;
        if (!Peek(cursor, json_data_indicator::kString))
          return Fail(cursor, JsonError::kUnexpectedChar);

        if (!ParseString(cursor, handler, &key))
          return false;

        if (!Call(cursor, handler.OnKey(key)))
          return false;

        if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
          return Fail(cursor, JsonError::kUnexpectedEnd);

        if (!Consume(cursor, json_data_indicator::kPairDivider))
          return Fail(cursor, JsonError::kUnexpectedChar);

        if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
          return Fail(cursor, JsonError::kUnexpectedEnd);

        if (!ParseValue(cursor, handler))
          return false;

        if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
          return Fail(cursor, JsonError::kUnexpectedEnd);

        // New element after the current element?
        if (Consume(cursor, json_data_indicator::kNewElement))
        {
          if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
            return Fail(cursor, JsonError::kUnexpectedEnd);

          continue;
        }

        if (Consume(cursor, json_data_indicator::kObjectEnd))
        {
          --cursor.depth;
          return Call(cursor, handler.OnObjectEnd());
        }

        return Fail(cursor, JsonError::kUnexpectedChar);
      }
    }

    template <JsonHandler Handler>
    bool ParseArray(JsonCursor& cursor, Handler& handler) noexcept
    {
      ++cursor.depth;
      if (cursor.depth > kMaxDepth)
        return Fail(cursor, JsonError::kDepthLimitExceeded);

      ++cursor.it; // Point to the character right after '['.
      if (!Call(cursor, handler.OnArrayBegin()))
        return false;

      if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
        return Fail(cursor, JsonError::kUnexpectedEnd);

      // Check if the array is empty.
      if (Consume(cursor, json_data_indicator::kArrayEnd))
        return Call(cursor, handler.OnArrayEnd());

      while (true)
      {
        if (!ParseValue(cursor, handler))
          return false;

        if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
          return Fail(cursor, JsonError::kUnexpectedEnd);

        // New element after the current element?
        if (Consume(cursor, json_data_indicator::kNewElement))
        {
          if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
            return Fail(cursor, JsonError::kUnexpectedEnd);

          continue;
        }

        if (Consume(cursor, json_data_indicator::kArrayEnd))
        {
          --cursor.depth;
          return Call(cursor, handler.OnArrayEnd());
        }

        return Fail(cursor, JsonError::kUnexpectedChar);
      }
    }

    template <JsonHandler Handler>
    bool ParseString(JsonCursor& cursor, Handler& handler, StringView* const key = nullptr) noexcept
    {
      ++cursor.it; // Point to the character right after the string begin indicator: '"'.

      const char* const begin = cursor.it;
      char*             write = cursor.it;
      while (cursor.it != cursor.end && *cursor.it != json_data_indicator::kString)
      {
        if (*cursor.it == json_escape::kBackslash) // Translate escape sequences.
        {
          if (!DecodeEscapeSequence(cursor, write))
            return false;
        }
        else
        {
          *write++ = *cursor.it;
        }

        ++cursor.it;
      }

      if (!Consume(cursor, json_data_indicator::kString))
        return Fail(cursor, JsonError::kUnterminatedString);

      StringView string = StringView(begin, static_cast<usize>(write - begin));
      if (key)
      {
        *key = string;
        return true;
      }
      else
      {
        return Call(cursor, handler.OnString(string));
      }
    }

    template <JsonHandler Handler>
    bool ParseNumber(JsonCursor& cursor, Handler& handler) noexcept
    {
      // Valid number grammar in a JSON: -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
      bool is_integer{true};
      const char* const begin = cursor.it;

      // -?
      Consume(cursor, '-');

      // (0|[1-9][0-9]*)
      {
        if (!IsValidDigit(cursor))
          return Fail(cursor, JsonError::kInvalidNumber);
        
        if (*cursor.it == '0')
        {
          ++cursor.it;
          if (IsValidDigit(cursor)) // Leading zeros are invalid.
            return Fail(cursor, JsonError::kInvalidNumber);
        }
        else
        {
          IterateValidDigits(cursor);
        }
      }

      // (\.[0-9]+)?
      if (Consume(cursor, json_data_indicator::kFloat))
      {
        is_integer = false;
        if (!IsValidDigit(cursor))
          return Fail(cursor, JsonError::kInvalidNumber);

        IterateValidDigits(cursor);
      }

      // ([eE][+-]?[0-9]+)?
      if (Consume(cursor, json_data_indicator::kLowerExponent) || Consume(cursor, json_data_indicator::kUpperExponent))
      {
        is_integer = false;
        static_cast<void>(Consume(cursor, '+') || Consume(cursor, '-'));

        if (!IsValidDigit(cursor))
          return Fail(cursor, JsonError::kInvalidNumber);

        IterateValidDigits(cursor);
      }

      StringView number = StringView(begin, static_cast<usize>(cursor.it - begin));
      if (is_integer)
      {
        if (const auto i = conversion::StringToNumber<int64>(number))
          return Call(cursor, handler.OnInteger(*i));
      }
      else
      {
        if (const auto d = conversion::StringToNumber<double>(number))
          return Call(cursor, handler.OnNumber(*d));
      }

      return Fail(cursor, JsonError::kInvalidNumber);
    }

    template <JsonHandler Handler>
    bool ParseLiteral(JsonCursor& cursor, Handler& handler) noexcept
    {
      switch(*cursor.it)
      {
      case json_data_indicator::kTrueBegin:
        return MatchLiteral(cursor, internal::kTrueLiteral)  && Call(cursor, handler.OnBool(true));

      case json_data_indicator::kFalseBegin:
        return MatchLiteral(cursor, internal::kFalseLiteral) && Call(cursor, handler.OnBool(false));

      case json_data_indicator::kNullBegin:
        return MatchLiteral(cursor, internal::kNullLiteral)  && Call(cursor, handler.OnNull());

      default:
        return Fail(cursor, JsonError::kUnexpectedChar);
      }
    }

  } // namespace internal

  template <JsonHandler Handler>
  //JsonParseResult ParseJson(StringView json_file, Handler& handler)
  JsonParseResult ParseJson(std::span<char> json_file, Handler& handler)
  {
    internal::JsonCursor cursor {
      .it    = json_file.data(),
      .begin = json_file.data(),
      .end   = json_file.data() + json_file.size()
    };

    internal::ConsumeBom(cursor.it, cursor.end); // Skip leading BOM (byte order mark) in case of presence.
    if (!SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace))
      internal::Fail(cursor, JsonError::kUnexpectedEnd);
    else if (internal::ParseValue(cursor, handler) && SkipUnusedData(cursor.it, cursor.end, IsWhiteSpace)) // A JSON always consists of one object.
      internal::Fail(cursor, JsonError::kUnexpectedChar);

    return internal::Error(cursor);
  }

} // namespace patronus::file_parser