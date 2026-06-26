module;

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

export module wqerror.tests.support;

export import weqeqq.error;

export namespace weqeqq::error::test {

enum class TestErrorCode {
  kReadOutOfBounds = 1,
  kInvalidSignature = 2,
  kChecksumMismatch = 3,
};

}

namespace std {

template <>
struct is_error_code_enum<weqeqq::error::test::TestErrorCode> : true_type {};

}

export namespace weqeqq::error::test {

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
      case TestErrorCode::kChecksumMismatch:
        return "checksum mismatch";
    }
    return "unknown test error";
  }
};

[[nodiscard]] inline const std::error_category& ErrorCategory() noexcept {
  static const TestErrorCategory category;
  return category;
}

[[nodiscard]] inline std::error_code make_error_code(
    TestErrorCode code) noexcept {
  return {static_cast<int>(code), ErrorCategory()};
}

[[nodiscard]] inline bool HasSubstr(std::string_view haystack,
                                    std::string_view needle) {
  return haystack.find(needle) != std::string_view::npos;
}

[[nodiscard]] inline bool HasAnsi(std::string_view text) {
  return text.find("\033[") != std::string_view::npos;
}

[[nodiscard]] inline std::string ReadFile(std::FILE* file) {
  if (file == nullptr) {
    return {};
  }
  std::fflush(file);
  std::rewind(file);

  std::string output;
  for (int ch = std::fgetc(file); ch != EOF; ch = std::fgetc(file)) {
    output.push_back(static_cast<char>(ch));
  }
  return output;
}

[[nodiscard]] inline weqeqq::error::Console ColorConsole() {
  weqeqq::error::Console console;
  console.no_color = false;
  console.width = 88;
  return console;
}

[[nodiscard]] inline TypedError<TestErrorCode> MakeStructuredErrorSample() {
  return TypedErrorBuilder(TestErrorCode::kReadOutOfBounds,
                           "read out of bounds")
      .Field("requested", 64)
      .Field("position", 128)
      .Field("remaining", 12)
      .Field("size", 140)
      .Details("Attempted to read more bytes than are available in the stream.")
      .Hint("Check the declared section length before decoding this block.")
      .Build();
}

[[nodiscard]] inline std::pair<Error, std::uint_least32_t>
MakeBuilderLocationError() {
  const std::uint_least32_t expected_line = __LINE__ + 1;
  auto error = ErrorBuilder("builder location").Build();
  return {std::move(error), expected_line};
}

[[nodiscard]] inline std::pair<TypedError<TestErrorCode>, std::uint_least32_t>
MakeTypedBuilderLocationError() {

  const std::uint_least32_t expected_line = __LINE__ + 1;
  auto error = TypedErrorBuilder(TestErrorCode::kInvalidSignature, "typed builder location").Build();
  return {std::move(error), expected_line};
}

[[nodiscard]] inline Error MakeChainedErrorSample() {
  return ErrorBuilder("failed to decode frame")
      .Code(make_error_code(TestErrorCode::kChecksumMismatch))
      .Field("frame", 7)
      .Hint("re-request the frame from the peer")
      .Cause(ErrorBuilder("read out of bounds while scanning header")
                 .NoTrace()
                 .Build())
      .Build();
}

}
