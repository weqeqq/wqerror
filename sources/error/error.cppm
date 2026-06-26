module;

#include <concepts>
#include <cstdio>
#include <exception>
#include <format>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

export module weqeqq.error:error;

import :field;
import :trace;

export namespace weqeqq::error {

struct ErrorInfo;
class Error;

template <typename... Args>
struct BasicFormatWithLocation {
  std::format_string<Args...> fmt;
  std::source_location location;

  template <typename T>
    requires std::convertible_to<const T&, std::string_view>
  consteval BasicFormatWithLocation(
      const T& format_string,
      std::source_location loc = std::source_location::current())
      : fmt(format_string), location(loc) {}
};

template <typename... Args>
using FormatWithLocation =
    BasicFormatWithLocation<std::type_identity_t<Args>...>;

struct DiagnosticOptions {

  int max_frames = 12;

  bool full_trace = false;
};

struct Console {

  std::FILE* file = stderr;

  bool no_color = false;

  int width = 0;
};

[[nodiscard]] std::string RenderPlain(const Error& error);
[[nodiscard]] std::string RenderDiagnostic(const Error& error,
                                           const Console& console,
                                           DiagnosticOptions options = {});

struct ErrorInfo {

  std::string title;

  std::vector<Field> fields;

  std::string details;

  std::string hint;

  std::source_location location = std::source_location::current();

  std::shared_ptr<const Error> cause;

  Trace trace;
};

class Error : public std::exception {
 public:

  explicit Error(ErrorInfo info);

  Error(ErrorInfo info, std::error_code code);
  ~Error() override = default;

  Error(const Error&) = default;
  Error(Error&&) noexcept = default;
  Error& operator=(const Error&) = default;
  Error& operator=(Error&&) noexcept = default;

  [[nodiscard]] std::error_code Code() const noexcept { return code_; }

  [[nodiscard]] bool HasCode() const noexcept { return has_code_; }

  [[nodiscard]] std::string_view Title() const noexcept { return title_; }

  [[nodiscard]] const std::vector<Field>& Fields() const noexcept {
    return fields_;
  }

  [[nodiscard]] std::string_view Details() const noexcept { return details_; }

  [[nodiscard]] std::string_view Hint() const noexcept { return hint_; }

  [[nodiscard]] std::source_location Location() const noexcept {
    return location_;
  }

  [[nodiscard]] const Field* FindField(std::string_view name) const noexcept;

  [[nodiscard]] const Error* Cause() const noexcept { return cause_.get(); }

  [[nodiscard]] bool HasCause() const noexcept { return cause_ != nullptr; }

  [[nodiscard]] const Trace& StackTrace() const noexcept { return trace_; }

  [[nodiscard]] bool HasTrace() const noexcept { return !trace_.Empty(); }

  [[nodiscard]] std::string Format(const Console& console,
                                   DiagnosticOptions options = {}) const {
    return RenderDiagnostic(*this, console, options);
  }

  [[nodiscard]] std::string Format(DiagnosticOptions options = {}) const {
    Console console;
    return RenderDiagnostic(*this, console, options);
  }

  [[nodiscard]] const char* what() const noexcept override {
    return plain_what_.c_str();
  }

 protected:

  [[nodiscard]] static std::string BuildPlainText(const Error& error);

 private:
  std::string title_;
  std::vector<Field> fields_;
  std::string details_;
  std::string hint_;
  std::source_location location_;
  std::shared_ptr<const Error> cause_;
  Trace trace_;
  std::error_code code_;
  bool has_code_ = false;
  std::string plain_what_;
};

}

namespace weqeqq::error {

inline Error::Error(ErrorInfo info)
    : title_(std::move(info.title)),
      fields_(std::move(info.fields)),
      details_(std::move(info.details)),
      hint_(std::move(info.hint)),
      location_(info.location),
      cause_(std::move(info.cause)),
      trace_(std::move(info.trace)),
      plain_what_(BuildPlainText(*this)) {}

inline Error::Error(ErrorInfo info, std::error_code code)
    : title_(std::move(info.title)),
      fields_(std::move(info.fields)),
      details_(std::move(info.details)),
      hint_(std::move(info.hint)),
      location_(info.location),
      cause_(std::move(info.cause)),
      trace_(std::move(info.trace)),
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

inline std::string Error::BuildPlainText(const Error& error) {
  return RenderPlain(error);
}

}
