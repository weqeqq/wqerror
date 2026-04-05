#include <gtest/gtest.h>

#include <type_traits>

#include "test_support.h"

static_assert(
    std::is_same_v<decltype(weqeqq::error::TypedErrorBuilder(
                       weqeqq::error::test::TestErrorCode::kReadOutOfBounds,
                       "boom")),
                   weqeqq::error::TypedErrorBuilder<
                       weqeqq::error::test::TestErrorCode>>);

namespace {

TEST(TypedErrorTest, TypedErrorPreservesStdErrorCodeAndTypedCode) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();

  EXPECT_TRUE(sample.error.HasCode());
  EXPECT_EQ(sample.error.TypedCode(),
            weqeqq::error::test::TestErrorCode::kReadOutOfBounds);
  EXPECT_EQ(
      sample.error.Code(),
      make_error_code(weqeqq::error::test::TestErrorCode::kReadOutOfBounds));
}

TEST(TypedErrorTest, TypedBuilderCapturesConstructionLocation) {
  const auto [error, expected_line] =
      weqeqq::error::test::MakeTypedBuilderLocationError();

  EXPECT_EQ(error.Location().line(), expected_line);
  EXPECT_EQ(error.TypedCode(),
            weqeqq::error::test::TestErrorCode::kInvalidSignature);
}

TEST(TypedErrorTest, TypedErrorSubclassCanBeConstructedDirectly) {
  const std::source_location location = std::source_location::current();
  const weqeqq::error::test::TestError error(
      weqeqq::error::test::TestErrorCode::kUnsupportedColorMode,
      "unsupported color mode",
      {weqeqq::error::Field("mode", "duotone")},
      "PSD duotone images are not supported by this decoder yet.",
      "Convert the image to RGB or grayscale before decoding.", location);

  EXPECT_EQ(error.TypedCode(),
            weqeqq::error::test::TestErrorCode::kUnsupportedColorMode);
  EXPECT_EQ(
      error.Code(),
      make_error_code(
          weqeqq::error::test::TestErrorCode::kUnsupportedColorMode));
  ASSERT_NE(error.FindField("mode"), nullptr);
  EXPECT_EQ(error.FindField("mode")->value, "duotone");
}

TEST(TypedErrorTest, NamedBuilderBuildCopiesSafely) {
  auto builder = weqeqq::error::TypedErrorBuilder(
      weqeqq::error::test::TestErrorCode::kInvalidSignature,
      "invalid signature");
  builder.Field("expected", "8BPS").Field("actual", "8BPX");

  const auto error = builder.Build();

  EXPECT_EQ(error.TypedCode(),
            weqeqq::error::test::TestErrorCode::kInvalidSignature);
  ASSERT_NE(error.FindField("actual"), nullptr);
  EXPECT_EQ(error.FindField("actual")->value, "8BPX");
}

}  // namespace
