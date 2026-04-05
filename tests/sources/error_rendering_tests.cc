#include <gtest/gtest.h>

#include <format>
#include <string_view>

#include "test_support.h"

namespace {

TEST(ErrorRenderingTest, PlainRenderingIsStableAndHasNoAnsi) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  const std::string expected = std::format(
      "error: read out of bounds\n"
      "  at: {}:{}:{}\n"
      "  in: {}\n"
      "\n"
      "  code:\n"
      "    weqeqq.test:1\n"
      "\n"
      "  context:\n"
      "    requested = 64\n"
      "    position  = 128\n"
      "    remaining = 12\n"
      "    size      = 140\n"
      "\n"
      "  details:\n"
      "    Attempted to read more bytes than are available in the stream.\n"
      "\n"
      "  hint:\n"
      "    Check the declared section length before decoding this block.",
      weqeqq::error::test::Basename(sample.location.file_name()),
      sample.location.line(), sample.location.column(),
      sample.location.function_name());

  EXPECT_EQ(std::string(sample.error.what()), expected);
  EXPECT_EQ(std::string(sample.error.what()).find("\033["), std::string::npos);
}

TEST(ErrorRenderingTest, PrettyRenderingWithoutColorMatchesSnapshot) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  const auto wrapped_function = weqeqq::error::internal::WrapText(
      sample.location.function_name(),
      weqeqq::error::internal::kWrapWidth -
          (4 + std::string_view("in").size() + 1));
  std::string function_block =
      std::format("│  in {}", wrapped_function.front());
  for (std::size_t i = 1; i < wrapped_function.size(); ++i) {
    function_block += std::format("\n│     {}", wrapped_function[i]);
  }
  const std::string expected = std::format(
      "╭─ ERROR read out of bounds\n"
      "│  at {}:{}:{}\n"
      "{}\n"
      "│\n"
      "├─ code\n"
      "│  weqeqq.test:1\n"
      "│\n"
      "├─ context\n"
      "│  requested • 64\n"
      "│  position  • 128\n"
      "│  remaining • 12\n"
      "│  size      • 140\n"
      "│\n"
      "├─ details\n"
      "│  Attempted to read more bytes than are available in the stream.\n"
      "│\n"
      "├─ hint\n"
      "│  Check the declared section length before decoding this block.\n"
      "╰─",
      weqeqq::error::test::Basename(sample.location.file_name()),
      sample.location.line(), sample.location.column(), function_block);

  EXPECT_EQ(sample.error.Pretty(weqeqq::error::ColorPrinting::kNever),
            expected);
}

TEST(ErrorRenderingTest, PrettyRenderingWithColorAddsAnsiButKeepsText) {
  const auto sample = weqeqq::error::test::MakeStructuredErrorSample();
  const std::string pretty =
      sample.error.Pretty(weqeqq::error::ColorPrinting::kAlways);

  EXPECT_NE(pretty.find("\033["), std::string::npos);
  EXPECT_NE(pretty.find("ERROR"), std::string::npos);
  EXPECT_NE(pretty.find("read out of bounds"), std::string::npos);
  EXPECT_NE(pretty.find("weqeqq.test:1"), std::string::npos);
}

TEST(ErrorRenderingTest, LongSectionsWrapDeterministically) {
  const std::source_location location = std::source_location::current();
  const auto error =
      weqeqq::error::ErrorBuilder("very long diagnostic", location)
          .Field("requested",
                 "abcdefghijklmnopqrstuvwxyz abcdefghijklmnopqrstuvwxyz "
                 "abcdefghijklmnopqrstuvwxyz")
          .Details(
              "This details block is intentionally long so the renderer must "
              "wrap it into multiple aligned lines without consulting the "
              "current terminal width.")
          .Hint(
              "This hint is also long enough to require wrapping and should "
              "stay aligned under the section body.")
          .Build();

  const std::string plain = error.what();
  const std::string pretty = error.Pretty(weqeqq::error::ColorPrinting::kNever);

  EXPECT_NE(plain.find("    requested = abcdefghijklmnopqrstuvwxyz"),
            std::string::npos);
  EXPECT_NE(plain.find("                abcdefghijklmnopqrstuvwxyz"),
            std::string::npos);
  EXPECT_NE(pretty.find("│  requested • abcdefghijklmnopqrstuvwxyz"),
            std::string::npos);
  EXPECT_NE(pretty.find("│              abcdefghijklmnopqrstuvwxyz"),
            std::string::npos);
}

TEST(ErrorRenderingTest, SourceLocationFromBuilderUsesConstructionSite) {
  const auto [error, expected_line] =
      weqeqq::error::test::MakeBuilderLocationError();

  EXPECT_EQ(error.Location().line(), expected_line);
  EXPECT_NE(std::string_view(error.Location().function_name())
                .find("MakeBuilderLocationError"),
            std::string_view::npos);
}

TEST(ErrorRenderingTest, BuilderStoresFieldsInInsertionOrder) {
  const auto error = weqeqq::error::ErrorBuilder("ordered fields")
                         .Field("first", 1)
                         .Field("second", 2)
                         .Field("third", 3)
                         .Build();

  ASSERT_EQ(error.Fields().size(), 3u);
  EXPECT_EQ(error.Fields()[0].name, "first");
  EXPECT_EQ(error.Fields()[1].name, "second");
  EXPECT_EQ(error.Fields()[2].name, "third");
  ASSERT_NE(error.FindField("second"), nullptr);
  EXPECT_EQ(error.FindField("second")->value, "2");
}

}  // namespace
