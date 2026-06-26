module;

#include <concepts>
#include <format>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

export module weqeqq.error:typed;

import :error;
import :field;
import :builder;

export namespace weqeqq::error {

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

template <ErrorCodeEnum Enum>
class TypedErrorBuilder : public ErrorBuilderBase<TypedErrorBuilder<Enum>> {
 public:

  template <typename... Args>
  explicit TypedErrorBuilder(Enum typed_code, FormatWithLocation<Args...> title,
                             Args&&... args)
      : typed_code_(typed_code),
        title_(std::format(title.fmt, std::forward<Args>(args)...)) {
    this->location_ = title.location;
  }

  [[nodiscard]] TypedError<Enum> Build() && {
    ErrorInfo info;
    info.title = std::move(title_);
    this->MoveCommonInto(info);
    return TypedError<Enum>(typed_code_, std::move(info));
  }

  [[nodiscard]] TypedError<Enum> Build() const& {
    ErrorInfo info;
    info.title = title_;
    this->CopyCommonInto(info);
    return TypedError<Enum>(typed_code_, std::move(info));
  }

 private:
  Enum typed_code_;
  std::string title_;
};

template <typename Enum, typename... Args>
TypedErrorBuilder(Enum, FormatWithLocation<Args...>, Args&&...)
    -> TypedErrorBuilder<Enum>;

}
