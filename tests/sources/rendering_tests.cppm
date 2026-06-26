module;

#include <cstddef>
#include <cstdint>
#include <string>

export module wqerror.tests.rendering;

import wqerror.tests.support;
import weqeqq.test;

namespace {
using namespace weqeqq::test;
namespace te = weqeqq::error::test;

const Suite kPlainRendering("plain-rendering", [] {
  Test("what() is stable and contains no ANSI", [] {
    const auto error = te::MakeStructuredErrorSample();
    const std::string what = error.what();

    Expect(te::HasAnsi(what), IsFalse());
    Expect(te::HasSubstr(what, "error: read out of bounds"));
    Expect(te::HasSubstr(what, "  at "));
    Expect(te::HasSubstr(what, "  code: "));
    Expect(te::HasSubstr(what, "weqeqq.test:1"));
    Expect(te::HasSubstr(what, "requested = 64"));
    Expect(te::HasSubstr(what, "size      = 140"));
    Expect(te::HasSubstr(what, "  help: "));
    Expect(te::HasSubstr(what, "  note: "));
  });

  Test("what() is identical across calls", [] {
    const auto error = te::MakeStructuredErrorSample();
    Expect(std::string(error.what()), Eq(std::string(error.what())));
  });

  Test("long context values wrap and stay aligned", [] {
    const auto error =
        weqeqq::error::ErrorBuilder("very long diagnostic")
            .Field("requested",
                   "abcdefghijklmnopqrstuvwxyz abcdefghijklmnopqrstuvwxyz "
                   "abcdefghijklmnopqrstuvwxyz")
            .Build();
    const std::string what = error.what();

    Expect(te::HasSubstr(what, "    requested = abcdefghijklmnopqrstuvwxyz"));
    Expect(te::HasSubstr(what, "                abcdefghijklmnopqrstuvwxyz"));
  });

  Test("the caused-by chain appears in plain output", [] {
    const auto error = te::MakeChainedErrorSample();
    const std::string what = error.what();

    Expect(te::HasSubstr(what, "error: failed to decode frame"));
    Expect(te::HasSubstr(
        what, "caused by: read out of bounds while scanning header"));
  });

  Test("builder keeps fields in insertion order", [] {
    const auto error = weqeqq::error::ErrorBuilder("ordered fields")
                           .Field("first", 1)
                           .Field("second", 2)
                           .Field("third", 3)
                           .Build();

    Require(error.Fields().size(), Eq(std::size_t{3}));
    Expect(error.Fields()[0].name, Eq(std::string("first")));
    Expect(error.Fields()[1].name, Eq(std::string("second")));
    Expect(error.Fields()[2].name, Eq(std::string("third")));
    Require(error.FindField("second"), NotNull());
    Expect(error.FindField("second")->value, Eq(std::string("2")));
  });

  Test("builder captures construction site location", [] {
    const auto [error, expected_line] = te::MakeBuilderLocationError();

    Expect(static_cast<std::uint_least32_t>(error.Location().line()),
           Eq(expected_line));
    Expect(te::HasSubstr(error.Location().function_name(),
                         "MakeBuilderLocationError"));
  });
});

const Suite kDiagnosticRendering("diagnostic-rendering", [] {
  Test("colored diagnostic carries the Rust-style structure and ANSI", [] {
    const auto error = te::MakeChainedErrorSample();
    auto console = te::ColorConsole();
    const std::string out = error.Format(console);

    Expect(te::HasAnsi(out), IsTrue());
    Expect(te::HasSubstr(out, "error: "));
    Expect(te::HasSubstr(out, "failed to decode frame"));
    Expect(te::HasSubstr(out, "\xe2\x94\x8c\xe2\x94\x80"));
    Expect(te::HasSubstr(out, "help: "));
    Expect(te::HasSubstr(out, "caused by: "));
  });

  Test("a bare error renders only headline and gutter", [] {
    const auto error = weqeqq::error::ErrorBuilder("bare error").NoTrace().Build();
    auto console = te::ColorConsole();
    const std::string out = error.Format(console);

    Expect(te::HasSubstr(out, "bare error"));
    Expect(te::HasSubstr(out, "\xe2\x94\x8c\xe2\x94\x80"));
    Expect(te::HasSubstr(out, "caused by: "), IsFalse());
    Expect(te::HasSubstr(out, "stack backtrace:"), IsFalse());
  });
});

}
