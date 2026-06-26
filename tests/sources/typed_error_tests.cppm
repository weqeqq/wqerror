module;

#include <cstdint>
#include <string>
#include <system_error>
#include <type_traits>

export module wqerror.tests.typed_error;

import wqerror.tests.support;
import weqeqq.test;

namespace {
using namespace weqeqq::test;
namespace te = weqeqq::error::test;

static_assert(
    std::is_same_v<
        decltype(weqeqq::error::TypedErrorBuilder(
            te::TestErrorCode::kReadOutOfBounds, "boom")),
        weqeqq::error::TypedErrorBuilder<te::TestErrorCode>>);

const Suite kTypedError("typed-error", [] {
  Test("preserves std::error_code and typed code", [] {
    const auto error = te::MakeStructuredErrorSample();

    Expect(error.HasCode(), IsTrue());
    Expect(error.TypedCode() == te::TestErrorCode::kReadOutOfBounds);
    Expect(error.Code() ==
           te::make_error_code(te::TestErrorCode::kReadOutOfBounds));
  });

  Test("formatted title substitutes arguments", [] {
    const auto error = weqeqq::error::ErrorBuilder("failed to open {} (uid {})",
                                                   "config.toml", 1000)
                           .Build();
    Expect(std::string(error.Title()),
           Eq(std::string("failed to open config.toml (uid 1000)")));
  });

  Test("typed builder captures construction location", [] {
    const auto [error, expected_line] = te::MakeTypedBuilderLocationError();

    Expect(static_cast<std::uint_least32_t>(error.Location().line()),
           Eq(expected_line));
    Expect(error.TypedCode() == te::TestErrorCode::kInvalidSignature);
  });

  Test("named builder Build() copies safely", [] {
    auto builder = weqeqq::error::TypedErrorBuilder(
        te::TestErrorCode::kInvalidSignature, "invalid signature");
    builder.Field("expected", "8BPS").Field("actual", "8BPX");

    const auto error = builder.Build();

    Expect(error.TypedCode() == te::TestErrorCode::kInvalidSignature);
    Require(error.FindField("actual"), NotNull());
    Expect(error.FindField("actual")->value, Eq(std::string("8BPX")));
  });
});

const Suite kCauseAndTrace("cause-and-trace", [] {
  Test("Cause() exposes the wrapped error", [] {
    const auto error = te::MakeChainedErrorSample();

    Require(error.HasCause(), IsTrue());
    Require(error.Cause(), NotNull());
    Expect(std::string(error.Cause()->Title()),
           Eq(std::string("read out of bounds while scanning header")));
  });

  Test("trace capture is on by default and disabled by NoTrace()", [] {
    const auto traced = weqeqq::error::ErrorBuilder("traced").Build();
    const auto untraced =
        weqeqq::error::ErrorBuilder("untraced").NoTrace().Build();

    Expect(traced.HasTrace(), IsTrue());
    Expect(untraced.HasTrace(), IsFalse());
  });

  Test("SetCaptureTraceByDefault flips the global policy", [] {
    weqeqq::error::SetCaptureTraceByDefault(false);
    const auto off = weqeqq::error::ErrorBuilder("off").Build();
    weqeqq::error::SetCaptureTraceByDefault(true);
    const auto on = weqeqq::error::ErrorBuilder("on").Build();

    Expect(off.HasTrace(), IsFalse());
    Expect(on.HasTrace(), IsTrue());
  });
});

}
