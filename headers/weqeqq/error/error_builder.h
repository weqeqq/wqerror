#pragma once

#include <source_location>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <weqeqq/error/error.h>

namespace weqeqq::error {

class ErrorBuilder {
 public:
  explicit ErrorBuilder(
      std::string title,
      std::source_location location = std::source_location::current())
      : title_(std::move(title)), location_(location) {}

  ErrorBuilder& Code(std::error_code code) noexcept {
    code_ = code;
    has_code_ = true;
    return *this;
  }

  ErrorBuilder& Field(weqeqq::error::Field field) {
    fields_.push_back(std::move(field));
    return *this;
  }

  template <typename T>
  ErrorBuilder& Field(std::string name, const T& value) {
    return Field(weqeqq::error::Field(std::move(name), value));
  }

  ErrorBuilder& Details(std::string details) {
    details_ = std::move(details);
    return *this;
  }

  ErrorBuilder& Hint(std::string hint) {
    hint_ = std::move(hint);
    return *this;
  }

  [[nodiscard]] Error Build() && {
    if (has_code_) {
      return Error(MakeInfo(), code_);
    }
    return Error(MakeInfo());
  }

  [[nodiscard]] Error Build() const & {
    if (has_code_) {
      return Error(MakeInfo(), code_);
    }
    return Error(MakeInfo());
  }

 protected:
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

 private:
  std::string title_;
  std::vector<weqeqq::error::Field> fields_;
  std::string details_;
  std::string hint_;
  std::source_location location_;
  std::error_code code_;
  bool has_code_ = false;
};

}  // namespace weqeqq::error
