#pragma once

#include <cstdint>
#include <optional>
#include <concepts>
#include <utility>

namespace patronus::utils
{

  inline double TicksToMilliseconds(uint64_t start_ticks, uint64_t end_ticks, uint64_t ticks_per_second)
  {
    if (ticks_per_second == 0u || end_ticks < start_ticks)
      return 0.;
    
    return static_cast<double>(end_ticks - start_ticks) * 1000. / static_cast<double>(ticks_per_second);
  }

  template <std::integral To, std::integral From>
  [[nodiscard]] constexpr std::optional<To> TryNarrow(From value) noexcept
  {
    if (!std::in_range<To>(value))
      return std::nullopt;

    return static_cast<To>(value);
  }

}  // namespace patronus::utils