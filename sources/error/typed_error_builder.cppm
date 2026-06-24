module;

#include <source_location>
#include <string>
#include <utility>
#include <vector>

export module weqeqq.error:typed_error_builder;

import :base_error;
import :field;
import :typed_error;

export namespace weqeqq::error {

/**
 * @brief Fluent builder for `TypedError<Enum>`.
 * @tparam Enum Error enum type satisfying `ErrorCodeEnum`.
 *
 * The builder captures `std::source_location` when it is created, not when
 * `Build()` is called.
 */
template <ErrorCodeEnum Enum>
class TypedErrorBuilder {
 public:
  /**
   * @brief Starts building a typed error.
   * @param typed_code Domain-specific enum value.
   * @param title Human-readable error summary.
   * @param location Source location stored in the final error.
   */
  explicit TypedErrorBuilder(
      Enum typed_code, std::string title,
      std::source_location location = std::source_location::current())
      : typed_code_(typed_code),
        title_(std::move(title)),
        location_(location) {}

  /**
   * @brief Appends a preconstructed field.
   * @param field Context field to append.
   * @return `*this`.
   */
  TypedErrorBuilder& Field(weqeqq::error::Field field) {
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
  TypedErrorBuilder& Field(std::string name, const T& value) {
    return Field(weqeqq::error::Field(std::move(name), value));
  }

  /**
   * @brief Replaces the details text.
   * @param details Details section text.
   * @return `*this`.
   */
  TypedErrorBuilder& Details(std::string details) {
    details_ = std::move(details);
    return *this;
  }

  /**
   * @brief Replaces the hint text.
   * @param hint Hint section text.
   * @return `*this`.
   */
  TypedErrorBuilder& Hint(std::string hint) {
    hint_ = std::move(hint);
    return *this;
  }

  /**
   * @brief Builds a typed error by moving builder state.
   * @return Final typed error.
   */
  [[nodiscard]] TypedError<Enum> Build() && {
    return TypedError<Enum>(typed_code_, MakeInfo());
  }

  /**
   * @brief Builds a typed error by copying builder state.
   * @return Final typed error.
   *
   * @note This overload leaves the builder reusable.
   */
  [[nodiscard]] TypedError<Enum> Build() const & {
    return TypedError<Enum>(typed_code_, MakeInfo());
  }

 private:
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

  Enum typed_code_;
  std::string title_;
  std::vector<weqeqq::error::Field> fields_;
  std::string details_;
  std::string hint_;
  std::source_location location_;
};

/**
 * @brief Deduction guide for `TypedErrorBuilder`.
 * @tparam Enum Error enum type.
 */
template <typename Enum>
TypedErrorBuilder(Enum, std::string,
                  std::source_location = std::source_location::current())
    -> TypedErrorBuilder<Enum>;

}  // namespace weqeqq::error
