module;

#include <format>
#include <memory>
#include <source_location>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

export module weqeqq.error:builder;

import :error;
import :field;
import :trace;

export namespace weqeqq::error {

template <typename Derived>
class ErrorBuilderBase {
 public:

  Derived& Field(weqeqq::error::Field field) {
    fields_.push_back(std::move(field));
    return Self();
  }

  template <typename T>
  Derived& Field(std::string name, const T& value) {
    return Field(weqeqq::error::Field(std::move(name), value));
  }

  Derived& Hint(std::string hint) {
    hint_ = std::move(hint);
    return Self();
  }

  Derived& Details(std::string details) {
    details_ = std::move(details);
    return Self();
  }

  Derived& Cause(Error cause) {
    cause_ = std::make_shared<const Error>(std::move(cause));
    return Self();
  }

  Derived& Trace() {
    trace_mode_ = TraceMode::kOn;
    return Self();
  }

  Derived& NoTrace() {
    trace_mode_ = TraceMode::kOff;
    return Self();
  }

 protected:
  ErrorBuilderBase() = default;

  void MoveCommonInto(ErrorInfo& info) {
    info.fields = std::move(fields_);
    info.details = std::move(details_);
    info.hint = std::move(hint_);
    info.cause = std::move(cause_);
    info.location = location_;
    info.trace = MakeTrace();
  }
  void CopyCommonInto(ErrorInfo& info) const {
    info.fields = fields_;
    info.details = details_;
    info.hint = hint_;
    info.cause = cause_;
    info.location = location_;
    info.trace = MakeTrace();
  }

  std::source_location location_{};

 private:
  enum class TraceMode { kDefault, kOn, kOff };

  [[nodiscard]] weqeqq::error::Trace MakeTrace() const {
    const bool capture =
        trace_mode_ == TraceMode::kOn ||
        (trace_mode_ == TraceMode::kDefault && CaptureTraceByDefault());
    return capture ? weqeqq::error::Trace::Capture()
                   : weqeqq::error::Trace{};
  }

  [[nodiscard]] Derived& Self() noexcept {
    return static_cast<Derived&>(*this);
  }

  std::vector<weqeqq::error::Field> fields_;
  std::string details_;
  std::string hint_;
  std::shared_ptr<const Error> cause_;
  TraceMode trace_mode_ = TraceMode::kDefault;
};

class ErrorBuilder : public ErrorBuilderBase<ErrorBuilder> {
 public:

  template <typename... Args>
  explicit ErrorBuilder(FormatWithLocation<Args...> title, Args&&... args)
      : title_(std::format(title.fmt, std::forward<Args>(args)...)) {
    location_ = title.location;
  }

  ErrorBuilder& Code(std::error_code code) noexcept {
    code_ = code;
    has_code_ = true;
    return *this;
  }

  [[nodiscard]] Error Build() && {
    ErrorInfo info;
    info.title = std::move(title_);
    MoveCommonInto(info);
    return has_code_ ? Error(std::move(info), code_) : Error(std::move(info));
  }

  [[nodiscard]] Error Build() const& {
    ErrorInfo info;
    info.title = title_;
    CopyCommonInto(info);
    return has_code_ ? Error(std::move(info), code_) : Error(std::move(info));
  }

 private:
  std::string title_;
  std::error_code code_;
  bool has_code_ = false;
};

}
