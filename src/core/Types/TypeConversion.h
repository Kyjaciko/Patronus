#pragma once

#include <optional>
#include <charconv>

#include "Types.h"

namespace patronus::conversion
{

  template <typename T>
  [[nodiscard]] inline std::optional<T> StringToNumber(const StringView& string_view) noexcept
  {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, char>, "The type has to be numeric!");

    T number{};
    auto [ptr, error] = std::from_chars(string_view.data(), string_view.data() + string_view.size(), number);

    // Checks if no errors occured and if the entire string was consumed.
    if (error == std::errc() && ptr == string_view.data() + string_view.size())
      return number;

    return std::nullopt;
  }

} // namespace patronus::conversion