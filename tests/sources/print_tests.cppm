module;

#include <cstdio>
#include <string>

export module wqerror.tests.print;

import wqerror.tests.support;
import weqeqq.test;

namespace {
using namespace weqeqq::test;
namespace te = weqeqq::error::test;

const Suite kPrintError("print-error", [] {
  Test("printing to a non-tty stream stays plain", [] {
    std::FILE* file = std::tmpfile();
    Require(file, NotNull());
    weqeqq::error::PrintError(te::MakeStructuredErrorSample(), file);
    const std::string output = te::ReadFile(file);
    std::fclose(file);

    Expect(te::HasAnsi(output), IsFalse());
    Expect(te::HasSubstr(output, "error: read out of bounds"));
    Expect(output.back(), Eq('\n'));
  });

  Test("printing through a color console emits ANSI", [] {
    std::FILE* file = std::tmpfile();
    Require(file, NotNull());
    auto console = te::ColorConsole();
    console.file = file;
    weqeqq::error::PrintError(te::MakeStructuredErrorSample(), console);
    const std::string output = te::ReadFile(file);
    std::fclose(file);

    Expect(te::HasAnsi(output), IsTrue());
    Expect(te::HasSubstr(output, "read out of bounds"));
  });
});

const Suite kField("field", [] {
  Test("formatting constructor renders values via std::format", [] {
    const weqeqq::error::Field field("count", 42);

    Expect(field.name, Eq(std::string("count")));
    Expect(field.value, Eq(std::string("42")));
  });

  Test("string constructor stores the value verbatim", [] {
    const weqeqq::error::Field field("mode", std::string("duotone"));

    Expect(field.name, Eq(std::string("mode")));
    Expect(field.value, Eq(std::string("duotone")));
  });
});

}
