#pragma once

#include <gtest/gtest.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace weqeqq::error::test {

enum class TestErrorCode {
  kReadOutOfBounds = 1,
  kInvalidSignature = 2,
  kUnsupportedColorMode = 3,
};

}  // namespace weqeqq::error::test

namespace std {

template <>
struct is_error_code_enum<weqeqq::error::test::TestErrorCode> : true_type {};

}  // namespace std

#include <weqeqq/error.h>

namespace weqeqq::error::test {

class TestErrorCategory final : public std::error_category {
 public:
  [[nodiscard]] const char* name() const noexcept override {
    return "weqeqq.test";
  }

  [[nodiscard]] std::string message(int value) const override {
    switch (static_cast<TestErrorCode>(value)) {
      case TestErrorCode::kReadOutOfBounds:
        return "read out of bounds";
      case TestErrorCode::kInvalidSignature:
        return "invalid signature";
      case TestErrorCode::kUnsupportedColorMode:
        return "unsupported color mode";
    }

    return "unknown test error";
  }
};

[[nodiscard]] inline const std::error_category& ErrorCategory() noexcept {
  static const TestErrorCategory category;
  return category;
}

[[nodiscard]] inline std::error_code make_error_code(TestErrorCode code) noexcept {
  return {static_cast<int>(code), ErrorCategory()};
}

class TestError : public weqeqq::error::TypedError<TestErrorCode> {
 public:
  using weqeqq::error::TypedError<TestErrorCode>::TypedError;

  TestError(TestErrorCode code, std::string title,
            std::vector<weqeqq::error::Field> fields = {},
            std::string details = {}, std::string hint = {},
            std::source_location location = std::source_location::current())
      : weqeqq::error::TypedError<TestErrorCode>(
            code, {.title = std::move(title),
                   .fields = std::move(fields),
                   .details = std::move(details),
                   .hint = std::move(hint),
                   .location = location}) {}
};

inline std::string Basename(std::string_view path) {
  const std::size_t pos = path.find_last_of("/\\");
  return pos == std::string_view::npos ? std::string(path)
                                       : std::string(path.substr(pos + 1));
}

inline std::string ReadFile(FILE* file) {
  if (file == nullptr) {
    return {};
  }
  std::fflush(file);
  std::rewind(file);

  std::string output;
  char buffer[256];
  while (true) {
    const std::size_t count = std::fread(buffer, 1, sizeof(buffer), file);
    output.append(buffer, count);
    if (count < sizeof(buffer)) {
      break;
    }
  }
  return output;
}

class ScopedEnvVar {
 public:
  explicit ScopedEnvVar(std::string name) : name_(std::move(name)) {
    const char* previous = std::getenv(name_.c_str());
    if (previous != nullptr) {
      had_previous_ = true;
      previous_ = previous;
    }
  }

  ScopedEnvVar(const ScopedEnvVar&) = delete;
  ScopedEnvVar& operator=(const ScopedEnvVar&) = delete;

  ~ScopedEnvVar() {
    if (had_previous_) {
      setenv(name_.c_str(), previous_.c_str(), 1);
    } else {
      unsetenv(name_.c_str());
    }
  }

  void Set(std::string_view value) {
    const std::string copy(value);
    setenv(name_.c_str(), copy.c_str(), 1);
  }

  void Clear() { unsetenv(name_.c_str()); }

 private:
  std::string name_;
  std::string previous_;
  bool had_previous_ = false;
};

struct StructuredErrorSample {
  weqeqq::error::TypedError<TestErrorCode> error;
  std::source_location location;
};

inline StructuredErrorSample MakeStructuredErrorSample() {
  const std::source_location location = std::source_location::current();
  return {
      .error = weqeqq::error::TypedErrorBuilder(
                   TestErrorCode::kReadOutOfBounds, "read out of bounds",
                   location)
                   .Field("requested", 64)
                   .Field("position", 128)
                   .Field("remaining", 12)
                   .Field("size", 140)
                   .Details("Attempted to read more bytes than are available "
                            "in the stream.")
                   .Hint("Check the declared section length before decoding "
                         "this block.")
                   .Build(),
      .location = location,
  };
}

inline std::pair<weqeqq::error::Error, std::uint_least32_t>
MakeBuilderLocationError() {
  const std::uint_least32_t expected_line = __LINE__ + 1;
  auto builder = weqeqq::error::ErrorBuilder("builder location");
  return {builder.Build(), expected_line};
}

inline std::pair<weqeqq::error::TypedError<TestErrorCode>, std::uint_least32_t>
MakeTypedBuilderLocationError() {
  constexpr TestErrorCode code = TestErrorCode::kInvalidSignature;
  constexpr const char* title = "typed builder location";
  const std::uint_least32_t expected_line = __LINE__ + 1;
  auto builder = weqeqq::error::TypedErrorBuilder(code, title);
  return {builder.Build(), expected_line};
}

}  // namespace weqeqq::error::test
