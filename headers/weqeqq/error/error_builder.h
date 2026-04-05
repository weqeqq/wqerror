/**
 * @file
 * @brief Builder for generic structured errors.
 */

#pragma once

#include <source_location>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <weqeqq/error/error.h>

namespace weqeqq::error {

/**
 * @brief Fluent builder for constructing `Error` instances.
 *
 * The builder captures `std::source_location` when it is created, not when
 * `Build()` is called.
 */
class ErrorBuilder {
 public:
  /**
   * @brief Starts building an error with the supplied title.
   * @param title Human-readable error summary.
   * @param location Source location stored in the final error.
   */
  explicit ErrorBuilder(
      std::string title,
      std::source_location location = std::source_location::current())
      : title_(std::move(title)), location_(location) {}

  /**
   * @brief Sets the associated `std::error_code`.
   * @param code Error code to store.
   * @return `*this`.
   */
  ErrorBuilder& Code(std::error_code code) noexcept {
    code_ = code;
    has_code_ = true;
    return *this;
  }

  /**
   * @brief Appends a preconstructed field.
   * @param field Context field to append.
   * @return `*this`.
   */
  ErrorBuilder& Field(weqeqq::error::Field field) {
    fields_.push_back(std::move(field));
    return *this;
  }

  /**
   * @brief Formats and appends a named field.
   * @tparam T Field value type.
   * @param name Field label.
   * @param value Field value.
   * @return `*this`.
   */
  template <typename T>
  ErrorBuilder& Field(std::string name, const T& value) {
    return Field(weqeqq::error::Field(std::move(name), value));
  }

  /**
   * @brief Replaces the details text.
   * @param details Details section text.
   * @return `*this`.
   */
  ErrorBuilder& Details(std::string details) {
    details_ = std::move(details);
    return *this;
  }

  /**
   * @brief Replaces the hint text.
   * @param hint Hint section text.
   * @return `*this`.
   */
  ErrorBuilder& Hint(std::string hint) {
    hint_ = std::move(hint);
    return *this;
  }

  /**
   * @brief Builds an `Error` by moving builder state.
   * @return Final structured error.
   */
  [[nodiscard]] Error Build() && {
    if (has_code_) {
      return Error(MakeInfo(), code_);
    }
    return Error(MakeInfo());
  }

  /**
   * @brief Builds an `Error` by copying builder state.
   * @return Final structured error.
   *
   * @note This overload leaves the builder reusable.
   */
  [[nodiscard]] Error Build() const & {
    if (has_code_) {
      return Error(MakeInfo(), code_);
    }
    return Error(MakeInfo());
  }

 protected:
  /**
   * @brief Copies builder state into an `ErrorInfo`.
   * @return Copied payload for the final error.
   */
  [[nodiscard]] ErrorInfo MakeInfo() const {
    return ErrorInfo{
        .title = title_,
        .fields = fields_,
        .details = details_,
        .hint = hint_,
        .location = location_,
    };
  }

  /**
   * @brief Moves builder state into an `ErrorInfo`.
   * @return Moved payload for the final error.
   */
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
