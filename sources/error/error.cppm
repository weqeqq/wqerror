

module;

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <format>
#include <source_location>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

export module weqeqq.error:base_error;

import :field;
import :color_printing;
import :render;
import :terminal;

export namespace weqeqq::error {

struct ErrorInfo;
class Error;

[[nodiscard]] inline std::string RenderPlain(const Error& error);
[[nodiscard]] inline std::string RenderPretty(const Error& error,
                                              bool use_color);

/**
 * @brief Shared error payload used to construct `Error` and `TypedError`.
 */
struct ErrorInfo {
  /** @brief Human-readable summary shown as the first error line. */
  std::string title;
  /** @brief Ordered context fields rendered in the context section. */
  std::vector<Field> fields;
  /** @brief Optional explanatory text rendered in the details section. */
  std::string details;
  /** @brief Optional remediation text rendered in the hint section. */
  std::string hint;
  /** @brief Source location captured for this error instance. */
  std::source_location location = std::source_location::current();
};

/**
 * @brief Structured exception with optional `std::error_code` metadata.
 *
 * `Error` stores its own plain-text representation, so `what()` remains stable
 * and free of ANSI escape sequences.
 */
class Error : public std::exception {
 public:
  /**
   * @brief Constructs an error without a `std::error_code`.
   * @param info Structured error payload.
   */
  explicit Error(ErrorInfo info);
  /**
   * @brief Constructs an error with a `std::error_code`.
   * @param info Structured error payload.
   * @param code Associated standard error code.
   */
  Error(ErrorInfo info, std::error_code code);
  /** @brief Destroys the error object. */
  ~Error() override = default;

  /** @brief Copies the error object. */
  Error(const Error&) = default;
  /** @brief Moves the error object. */
  Error(Error&&) noexcept = default;
  /** @brief Replaces this error with a copy of another error. */
  Error& operator=(const Error&) = default;
  /** @brief Replaces this error with a moved-from error. */
  Error& operator=(Error&&) noexcept = default;

  /**
   * @brief Returns the associated `std::error_code`.
   * @return Stored error code, or a default-constructed code when no explicit
   * code was supplied.
   */
  [[nodiscard]] std::error_code Code() const noexcept { return code_; }
  /**
   * @brief Reports whether the error was constructed with an explicit code.
   * @return `true` when `Code()` was explicitly set.
   */
  [[nodiscard]] bool HasCode() const noexcept { return has_code_; }
  /**
   * @brief Returns the error title.
   * @return Human-readable summary.
   */
  [[nodiscard]] std::string_view Title() const noexcept { return title_; }
  /**
   * @brief Returns the context fields in insertion order.
   * @return Immutable reference to the stored fields.
   */
  [[nodiscard]] const std::vector<Field>& Fields() const noexcept {
    return fields_;
  }
  /**
   * @brief Returns the optional details text.
   * @return Details section contents.
   */
  [[nodiscard]] std::string_view Details() const noexcept { return details_; }
  /**
   * @brief Returns the optional hint text.
   * @return Hint section contents.
   */
  [[nodiscard]] std::string_view Hint() const noexcept { return hint_; }
  /**
   * @brief Returns the captured source location.
   * @return Source location stored in this error.
   */
  [[nodiscard]] std::source_location Location() const noexcept {
    return location_;
  }
  /**
   * @brief Finds the first field with the requested name.
   * @param name Field name to search for.
   * @return Pointer to the first matching field, or `nullptr` when not found.
   */
  [[nodiscard]] const Field* FindField(std::string_view name) const noexcept;
  /**
   * @brief Returns the pretty formatted representation of the error.
   * @param mode Color handling policy.
   * @return Pretty-rendered string with optional ANSI color.
   *
   * @note `ColorPrinting::kAuto` checks color support against `stderr`.
   */
  [[nodiscard]] std::string Pretty(
      ColorPrinting mode = ColorPrinting::kAuto) const;
  /**
   * @brief Returns the stable plain-text representation of the error.
   * @return Null-terminated plain-text message.
   *
   * The returned text contains no ANSI escape sequences and matches the plain
   * renderer used for deterministic diagnostics.
   */
  [[nodiscard]] const char* what() const noexcept override {
    return plain_what_.c_str();
  }

 protected:
  /**
   * @brief Builds the plain-text representation used by `what()`.
   * @param error Error to render.
   * @return Plain-text rendering.
   *
   * @note This helper exists for subclasses that need to reuse the same plain
   * rendering behavior.
   */
  [[nodiscard]] static std::string BuildPlainText(const Error& error);

 private:
  std::string title_;
  std::vector<Field> fields_;
  std::string details_;
  std::string hint_;
  std::source_location location_;
  std::error_code code_;
  bool has_code_ = false;
  std::string plain_what_;
};

}  // namespace weqeqq::error

namespace weqeqq::error {

inline Error::Error(ErrorInfo info)
    : title_(std::move(info.title)),
      fields_(std::move(info.fields)),
      details_(std::move(info.details)),
      hint_(std::move(info.hint)),
      location_(info.location),
      plain_what_(BuildPlainText(*this)) {}

inline Error::Error(ErrorInfo info, std::error_code code)
    : title_(std::move(info.title)),
      fields_(std::move(info.fields)),
      details_(std::move(info.details)),
      hint_(std::move(info.hint)),
      location_(info.location),
      code_(code),
      has_code_(true),
      plain_what_(BuildPlainText(*this)) {}

inline const Field* Error::FindField(std::string_view name) const noexcept {
  for (const auto& field : fields_) {
    if (field.name == name) {
      return &field;
    }
  }
  return nullptr;
}

inline std::string Error::Pretty(ColorPrinting mode) const {
  return RenderPretty(*this, ShouldUseColor(mode, stderr));
}

inline std::string Error::BuildPlainText(const Error& error) {
  return RenderPlain(error);
}

}  // namespace weqeqq::error

namespace weqeqq::error {

inline std::string RenderPlain(const Error& error) {
  std::string out;
  out.reserve(256);

  AppendLine(out, std::format("error: {}", error.Title()));
  AppendLine(
      out, std::format("  at: {}:{}:{}", Basename(error.Location().file_name()),
                       error.Location().line(), error.Location().column()));
  AppendLine(out, std::format("  in: {}", error.Location().function_name()));

  if (error.HasCode()) {
    out.push_back('\n');
    AppendLine(out, "  code:");
    AppendLine(out, std::format("    {}", RenderCodeValue(error.Code())));
  }

  if (!error.Fields().empty()) {
    out.push_back('\n');
    AppendLine(out, "  context:");
    std::size_t max_name = 0;
    for (const auto& field : error.Fields()) {
      max_name = std::max(max_name, field.name.size());
    }
    const std::string indent(max_name + 7, ' ');
    for (const auto& field : error.Fields()) {
      const std::string prefix =
          std::format("    {:<{}} = ", field.name, max_name);
      const auto wrapped = WrapText(field.value, kWrapWidth - prefix.size());
      if (wrapped.empty()) {
        AppendLine(out, prefix);
        continue;
      }
      AppendLine(out, std::format("{}{}", prefix, wrapped.front()));
      for (std::size_t i = 1; i < wrapped.size(); ++i) {
        AppendLine(out, std::format("{}{}", indent, wrapped[i]));
      }
    }
  }

  if (!error.Details().empty()) {
    out.push_back('\n');
    AppendLine(out, "  details:");
    const auto wrapped = WrapText(error.Details(), kWrapWidth - 4);
    for (const auto& line : wrapped) {
      AppendLine(out, std::format("    {}", line));
    }
  }

  if (!error.Hint().empty()) {
    out.push_back('\n');
    AppendLine(out, "  hint:");
    const auto wrapped = WrapText(error.Hint(), kWrapWidth - 4);
    for (const auto& line : wrapped) {
      AppendLine(out, std::format("    {}", line));
    }
  }

  if (!out.empty() && out.back() == '\n') {
    out.pop_back();
  }

  return out;
}

inline std::string RenderPretty(const Error& error, bool use_color) {
  const Theme theme{use_color};
  std::string out;
  out.reserve(512);

  AppendLine(out,
             std::format("{}╭─{} {}{}{} {}{}{}", theme.Border(), theme.Reset(),
                         theme.Badge(), "ERROR", theme.Reset(), theme.Title(),
                         error.Title(), theme.Reset()));

  AppendPrettyMeta(
      out, theme, "at",
      std::format("{}:{}:{}", Basename(error.Location().file_name()),
                  error.Location().line(), error.Location().column()));
  AppendPrettyMeta(out, theme, "in", error.Location().function_name());

  const bool has_extra_sections = error.HasCode() || !error.Fields().empty() ||
                                  !error.Details().empty() ||
                                  !error.Hint().empty();
  if (has_extra_sections) {
    AppendPrettyBlank(out, theme);
  }

  bool has_previous_section = false;

  if (error.HasCode()) {
    AppendPrettySectionHeader(out, theme, "code");
    AppendPrettyBody(out, theme, RenderCodeValue(error.Code()), theme.Code());
    has_previous_section = true;
  }

  if (!error.Fields().empty()) {
    if (has_previous_section) {
      AppendPrettyBlank(out, theme);
    }
    AppendPrettySectionHeader(out, theme, "context");
    std::size_t max_name = 0;
    for (const auto& field : error.Fields()) {
      max_name = std::max(max_name, field.name.size());
    }
    const std::string continuation =
        std::format("{}│{}  {}", theme.Border(), theme.Reset(),
                    std::string(max_name + 3, ' '));
    for (const auto& field : error.Fields()) {
      const std::string prefix =
          std::format("{}│{}  {}{:<{}}{} {}•{} ", theme.Border(), theme.Reset(),
                      theme.FieldName(), field.name, max_name, theme.Reset(),
                      theme.Separator(), theme.Reset());
      const auto wrapped = WrapText(field.value, kWrapWidth - (max_name + 7));
      if (wrapped.empty()) {
        AppendLine(out, prefix);
        continue;
      }
      AppendLine(out, std::format("{}{}", prefix, wrapped.front()));
      for (std::size_t i = 1; i < wrapped.size(); ++i) {
        AppendLine(out, std::format("{}{}", continuation, wrapped[i]));
      }
    }
    has_previous_section = true;
  }

  if (!error.Details().empty()) {
    if (has_previous_section) {
      AppendPrettyBlank(out, theme);
    }
    AppendPrettySectionHeader(out, theme, "details");
    AppendPrettyBody(out, theme, error.Details());
    has_previous_section = true;
  }

  if (!error.Hint().empty()) {
    if (has_previous_section) {
      AppendPrettyBlank(out, theme);
    }
    AppendPrettySectionHeader(out, theme, "hint");
    AppendPrettyBody(out, theme, error.Hint());
  }

  AppendLine(out, std::format("{}╰─{}", theme.Border(), theme.Reset()));

  if (!out.empty() && out.back() == '\n') {
    out.pop_back();
  }

  return out;
}

}  // namespace weqeqq::error
