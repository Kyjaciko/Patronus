#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace patronus
{

  using String     = std::string;
  using StringView = std::string_view;
  using uint8      = std::uint8_t;
  using uint32     = std::uint32_t;
  using int32      = std::int32_t;
  using int64      = std::int64_t;
  using size       = std::ptrdiff_t;
  using usize      = std::size_t;

} // namespace patronus