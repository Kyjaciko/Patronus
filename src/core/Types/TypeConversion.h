#pragma once

#include <concepts>
#include <optional>
#include <charconv>

#include "Types.h"

namespace patronus::conversion
{

  template <typename T>
  concept Numeric = std::is_arithmetic_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool> && !std::is_same_v<std::remove_cv_t<T>, char>;

  template <Numeric T>
  [[nodiscard]] inline std::optional<T> StringToNumber(const StringView& string_view) noexcept
  {
    T number{};
    auto [ptr, error] = std::from_chars(string_view.data(), string_view.data() + string_view.size(), number);

    // Checks if no errors occured and if the entire string was consumed.
    if (error == std::errc() && ptr == string_view.data() + string_view.size())
      return number;

    return std::nullopt;
  }

} // namespace patronus::conversion