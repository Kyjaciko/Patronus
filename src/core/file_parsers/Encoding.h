#pragma once

#include "core/Types/Types.h"

namespace patronus::encoding::utf8
{

  // UTF-8 represents every Unicode code point using 1-4 bytes.
  // The first byte of a UTF-8 sequence uses leading bits to signal how many bytes make up the character,
  // and any continuation bytes start with '10'.
  inline constexpr uint32 kOneByteLead{0x00};        // UTF-8: 0xxx xxxx.                               Code points U+0000  to U+007F. (1 byte UTF-8 is identical to ASCII)
  inline constexpr uint32 kTwoByteLead{0xC0};        // UTF-8: 110x xxxx 10xx xxxx.                     Code points U+0080  to U+07FF.
  inline constexpr uint32 kThreeByteLead{0xE0};      // UTF-8: 1110 xxxx 10xx xxxx 10xx xxxx.           Code points U+0800  to U+FFFF.
  inline constexpr uint32 kFourByteLead{0xF0};       // UTF-8: 1111 0xxx 10xx xxxx 10xx xxxx 10xx xxxx. Code points U+10000 to U+10FFFF.
  inline constexpr uint32 kContinuationPrefix{0x80};

  inline constexpr uint32 kMaxOneByteCodePoint{0x7F};
  inline constexpr uint32 kMaxTwoByteCodePoint{0x7FF};
  inline constexpr uint32 kMaxThreeByteCodePoint{0xFFFF};
  inline constexpr uint32 kMaxFourByteCodePoint{0x10FFFF};

  inline constexpr uint32 kContinuationPayloadBits{6u};
  inline constexpr uint32 kContinuationPayloadMask{0x3F};

  // Returns the byte count of the UTF-8 encoding.
  // If the return value is 0, then the passed code point is above U+10FFFF.
  inline uint32 EncodeCodePoint(const uint32 code_point, char (&utf8_out)[4]) noexcept
  {
    if (code_point <= kMaxOneByteCodePoint)
    {
      utf8_out[0] = static_cast<char>(kOneByteLead        | code_point);
      return 1u;
    }
    else if (code_point <= kMaxTwoByteCodePoint)
    {
      utf8_out[0] = static_cast<char>(kTwoByteLead        | (code_point >> kContinuationPayloadBits));
      utf8_out[1] = static_cast<char>(kContinuationPrefix | (code_point &  kContinuationPayloadMask));
      return 2u;
    }
    else if (code_point <= kMaxThreeByteCodePoint)
    {
      utf8_out[0] = static_cast<char>(kThreeByteLead      | (code_point  >> kContinuationPayloadBits  * 2u));
      utf8_out[1] = static_cast<char>(kContinuationPrefix | ((code_point >> kContinuationPayloadBits) & kContinuationPayloadMask));
      utf8_out[2] = static_cast<char>(kContinuationPrefix | (code_point  &  kContinuationPayloadMask));
      return 3u;
    }
    else if (code_point <= kMaxFourByteCodePoint)
    {
      utf8_out[0] = static_cast<char>(kFourByteLead       | (code_point  >> kContinuationPayloadBits * 3u));
      utf8_out[1] = static_cast<char>(kContinuationPrefix | ((code_point >> kContinuationPayloadBits * 2u) & kContinuationPayloadMask));
      utf8_out[2] = static_cast<char>(kContinuationPrefix | ((code_point >> kContinuationPayloadBits)      & kContinuationPayloadMask));
      utf8_out[3] = static_cast<char>(kContinuationPrefix | (code_point  &  kContinuationPayloadMask));
      return 4u;
    }

    return 0u;
  }

} // namespace patronus::encoding::utf8