#pragma once

#include <source_location>
#include <string>
#include <utility>
#include <vector>

#include <weqeqq/error/typed_error.h>

namespace weqeqq::error {

template <ErrorCodeEnum Enum>
class TypedErrorBuilder {
 public:
  explicit TypedErrorBuilder(
      Enum typed_code, std::string title,
      std::source_location location = std::source_location::current())
      : typed_code_(typed_code),
        title_(std::move(title)),
        location_(location) {}

  TypedErrorBuilder& Field(weqeqq::error::Field field) {
    fields_.push_back(std::move(field));
    return *this;
  }

  template <typename T>
  TypedErrorBuilder& Field(std::string name, const T& value) {
    return Field(weqeqq::error::Field(std::move(name), value));
  }

  TypedErrorBuilder& Details(std::string details) {
    details_ = std::move(details);
    return *this;
  }

  TypedErrorBuilder& Hint(std::string hint) {
    hint_ = std::move(hint);
    return *this;
  }

  [[nodiscard]] TypedError<Enum> Build() && {
    return TypedError<Enum>(typed_code_, MakeInfo());
  }

  [[nodiscard]] TypedError<Enum> Build() const & {
    return TypedError<Enum>(typed_code_, MakeInfo());
  }

 private:
  [[nodiscard]] ErrorInfo MakeInfo() const {
    return ErrorInfo{
        .title = title_,
        .fields = fields_,
        .details = details_,
        .hint = hint_,
        .location = location_,
    };
  }

  [[nodiscard]] ErrorInfo MakeInfo() {
    return ErrorInfo{
        .title = std::move(title_),
        .fields = std::move(fields_),
        .details = std::move(details_),
        .hint = std::move(hint_),
        .location = location_,
    };
  }

  Enum typed_code_;
  std::string title_;
  std::vector<weqeqq::error::Field> fields_;
  std::string details_;
  std::string hint_;
  std::source_location location_;
};

template <typename Enum>
TypedErrorBuilder(Enum, std::string,
                  std::source_location = std::source_location::current())
    -> TypedErrorBuilder<Enum>;

}  // namespace weqeqq::error
