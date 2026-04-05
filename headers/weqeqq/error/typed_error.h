#pragma once

#include <concepts>
#include <system_error>
#include <type_traits>
#include <utility>

#include <weqeqq/error/error.h>

namespace weqeqq::error {

template <typename Enum>
concept ErrorCodeEnum =
    std::is_enum_v<Enum> && std::is_error_code_enum_v<Enum> &&
    requires(Enum value) {
      { make_error_code(value) } -> std::convertible_to<std::error_code>;
    };

template <ErrorCodeEnum Enum>
class TypedError : public Error {
 public:
  TypedError(Enum typed_code, ErrorInfo info)
      : Error(std::move(info), make_error_code(typed_code)),
        typed_code_(typed_code) {}

  [[nodiscard]] Enum TypedCode() const noexcept { return typed_code_; }

 private:
  Enum typed_code_;
};

}  // namespace weqeqq::error
