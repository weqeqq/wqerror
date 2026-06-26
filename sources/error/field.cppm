module;

#include <concepts>
#include <format>
#include <string>
#include <type_traits>
#include <utility>

export module weqeqq.error:field;

export namespace weqeqq::error {

struct Field {

  std::string name;

  std::string value;

  Field() = default;

  Field(std::string field_name, std::string field_value)
      : name(std::move(field_name)), value(std::move(field_value)) {}

  template <typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, Field> &&
             std::constructible_from<std::string, T>)
  Field(T&& field_name, std::string field_value)
      : name(std::forward<T>(field_name)), value(std::move(field_value)) {}

  template <typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, Field> &&
             (!std::constructible_from<std::string, T>))
  Field(std::string field_name, const T& field_value)
      : name(std::move(field_name)), value(std::format("{}", field_value)) {}
};

}
