/**
 * @file
 * @brief Strongly typed structured errors backed by `std::error_code`.
 */

#pragma once

#include <concepts>
#include <system_error>
#include <type_traits>
#include <utility>

#include <weqeqq/error/error.h>

namespace weqeqq::error {

/**
 * @brief Constraint for enums that can be used with `TypedError`.
 *
 * Valid enums must be recognized as `std::error_code` enums and provide a
 * `make_error_code(Enum)` overload.
 */
template <typename Enum>
concept ErrorCodeEnum =
    std::is_enum_v<Enum> && std::is_error_code_enum_v<Enum> &&
    requires(Enum value) {
      { make_error_code(value) } -> std::convertible_to<std::error_code>;
    };

/**
 * @brief Structured error that preserves its original enum code.
 * @tparam Enum Error enum type satisfying `ErrorCodeEnum`.
 */
template <ErrorCodeEnum Enum>
class TypedError : public Error {
 public:
  /**
   * @brief Constructs a typed error from an enum code and shared payload.
   * @param typed_code Domain-specific enum value.
   * @param info Structured error payload.
   */
  TypedError(Enum typed_code, ErrorInfo info)
      : Error(std::move(info), make_error_code(typed_code)),
        typed_code_(typed_code) {}

  /**
   * @brief Returns the original enum value used to construct the error.
   * @return Typed error code.
   */
  [[nodiscard]] Enum TypedCode() const noexcept { return typed_code_; }

 private:
  Enum typed_code_;
};

}  // namespace weqeqq::error
