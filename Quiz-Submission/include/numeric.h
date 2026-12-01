#ifndef QUIZ_SUBMISSION_NUMERIC_H_
#define QUIZ_SUBMISSION_NUMERIC_H_

#include <cmath>
#include <concepts>
#include <ranges>
#include <span>
#include <type_traits>

namespace quiz {

// Ordered, mutable standard numeric values; bool is not a numeric container.
template <typename T>
concept Numeric = (std::integral<T> || std::floating_point<T>) &&
                  !std::same_as<T, bool> && !std::is_const_v<T> &&
                  !std::is_volatile_v<T>;

// NaNs follow all other numbers and are equivalent to each other for ordering.
// Infinities use natural order; signed zeros compare equivalent.
template <Numeric T>
inline bool NumericLess(T left, T right) {
  if constexpr (std::floating_point<T>) {
    if (std::isnan(left)) {
      return false;
    }
    if (std::isnan(right)) {
      return true;
    }
  }
  return left < right;
}

namespace internal {

template <typename T>
inline constexpr bool kDynamicSpan = false;

template <typename T>
inline constexpr bool kDynamicSpan<std::span<T>> = true;

template <typename R>
concept NumericRange = std::ranges::contiguous_range<R> &&
    std::ranges::sized_range<R> && Numeric<std::ranges::range_value_t<R>> &&
    std::same_as<std::ranges::range_reference_t<R>,
                 std::ranges::range_value_t<R>&>;

}  // namespace internal
}  // namespace quiz

#endif  // QUIZ_SUBMISSION_NUMERIC_H_
