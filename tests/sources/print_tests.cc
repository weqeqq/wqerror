#include <gtest/gtest.h>

#include <memory>

#include "test_support.h"

namespace {

TEST(PrintErrorTest, PrintErrorNeverModeWritesPrettyOutputAndNewline) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  std::unique_ptr<FILE, int (*)(FILE*)> file(std::tmpfile(), std::fclose);
  ASSERT_NE(file.get(), nullptr);

  weqeqq::error::PrintError(sample.error, weqeqq::error::ColorPrinting::kNever,
                            file.get());

  const std::string output = weqeqq::error::test::ReadFile(file.get());
  EXPECT_EQ(output,
            sample.error.Pretty(weqeqq::error::ColorPrinting::kNever) + "\n");
  EXPECT_EQ(output.find("\033["), std::string::npos);
}

TEST(PrintErrorTest, PrintErrorAlwaysModeForcesColorOnNonTtyStreams) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  std::unique_ptr<FILE, int (*)(FILE*)> file(std::tmpfile(), std::fclose);
  ASSERT_NE(file.get(), nullptr);

  weqeqq::error::PrintError(sample.error, weqeqq::error::ColorPrinting::kAlways,
                            file.get());

  const std::string output = weqeqq::error::test::ReadFile(file.get());
  EXPECT_NE(output.find("\033["), std::string::npos);
}

TEST(PrintErrorTest, PrintErrorAutoModeStaysPlainOnNonTtyStreams) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  std::unique_ptr<FILE, int (*)(FILE*)> file(std::tmpfile(), std::fclose);
  ASSERT_NE(file.get(), nullptr);

  weqeqq::error::PrintError(sample.error, weqeqq::error::ColorPrinting::kAuto,
                            file.get());

  const std::string output = weqeqq::error::test::ReadFile(file.get());
  EXPECT_EQ(output.find("\033["), std::string::npos);
}

TEST(PrintErrorTest, NoColorSuppressesAutoColorDetection) {
  weqeqq::error::test::ScopedEnvVar no_color("NO_COLOR");
  no_color.Set("1");

  EXPECT_FALSE(weqeqq::error::internal::ShouldUseColor(
      weqeqq::error::ColorPrinting::kAuto, stderr));
  EXPECT_TRUE(weqeqq::error::internal::ShouldUseColor(
      weqeqq::error::ColorPrinting::kAlways, stderr));

  no_color.Clear();
}

TEST(PrintErrorTest, BasicFieldConstructorFormatsValuesViaStdFormat) {
  const weqeqq::error::Field field("count", 42);

  EXPECT_EQ(field.name, "count");
  EXPECT_EQ(field.value, "42");
}

}  // namespace
