/**
 * @file
 * @brief Named context values attached to structured errors.
 */

#pragma once

#include <concepts>
#include <format>
#include <string>
#include <type_traits>
#include <utility>

namespace weqeqq::error {

/**
 * @brief A named context entry rendered inside the error context section.
 *
 * Builders preserve insertion order, so fields appear in rendered output in
 * the same order they were added.
 */
struct Field {
  /** @brief Field label shown in rendered output. */
  std::string name;
  /** @brief Preformatted field value shown in rendered output. */
  std::string value;

  /** @brief Constructs an empty field. */
  Field() = default;

  /**
   * @brief Constructs a field from explicit string name and value.
   * @param field_name Field label.
   * @param field_value Rendered field value.
   */
  Field(std::string field_name, std::string field_value)
      : name(std::move(field_name)), value(std::move(field_value)) {}

  /**
   * @brief Constructs a field from a string-like name and explicit string
   * value.
   * @tparam T String-like type accepted by `std::string`.
   * @param field_name Field label.
   * @param field_value Rendered field value.
   */
  template <typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, Field> &&
             std::constructible_from<std::string, T>)
  Field(T&& field_name, std::string field_value)
      : name(std::forward<T>(field_name)), value(std::move(field_value)) {}

  /**
   * @brief Constructs a field by formatting an arbitrary value.
   * @tparam T Value type accepted by `std::format("{}", value)`.
   * @param field_name Field label.
   * @param field_value Value to format and store.
   *
   * @note Custom types must provide a matching `std::formatter`
   * specialization.
   */
  template <typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, Field> &&
             (!std::constructible_from<std::string, T>))
  Field(std::string field_name, const T& field_value)
      : name(std::move(field_name)), value(std::format("{}", field_value)) {}
};

}  // namespace weqeqq::error
