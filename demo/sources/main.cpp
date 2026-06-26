#include <cstdio>
#include <string>
#include <system_error>

import weqeqq.error;

namespace {

using weqeqq::error::Error;
using weqeqq::error::ErrorBuilder;
using weqeqq::error::ErrorInfo;
using weqeqq::error::Trace;

Error MakeOpenError(const std::string& path) {
  return ErrorBuilder("permission denied while opening {}", path)
      .Code(std::make_error_code(std::errc::permission_denied))
      .NoTrace()
      .Build();
}

Error MakeConfigError() {
  const std::string path = "/etc/weqeqq/config.toml";
  return ErrorBuilder("failed to load configuration")
      .Code(std::make_error_code(std::errc::no_such_file_or_directory))
      .Field("path", path)
      .Field("attempt", 3)
      .Field("uid", 1000)
      .Details(
          "The loader walked every search path but the last candidate could "
          "not be opened.")
      .Hint("Create the file or set WEQEQQ_CONFIG to point at an existing one.")
      .Cause(MakeOpenError(path))
      .Build();
}

Error MakeDirectError() {
  return Error(ErrorInfo{
      .title = "constructed straight from ErrorInfo",
      .fields = {{"source", "ErrorInfo"}, {"trace", "manual"}},
      .hint = "use Error(ErrorInfo{...}) when you do not need the builder",
      .trace = Trace::Capture(),
  });
}

Error MakeDirectCodedError() {
  return Error(ErrorInfo{.title = "raw error carrying a code"},
              std::make_error_code(std::errc::io_error));
}

void Section(const char* heading) {
  std::printf("\n\033[1m== %s ==\033[0m\n\n", heading);
}

}

int main() {
  const Error config = MakeConfigError();

  Section("PrintError to stdout (color when this is a TTY)");
  weqeqq::error::PrintError(config, stdout);

  Section("A minimal error — only a formatted title");
  weqeqq::error::PrintError(ErrorBuilder("connection reset by peer").Build(),
                            stdout);

  Section("Full backtrace via DiagnosticOptions");
  weqeqq::error::PrintError(config, stdout, {.full_trace = true});

  Section("Direct construction via ErrorInfo (no builder, manual trace)");
  weqeqq::error::PrintError(MakeDirectError(), stdout);

  Section("Direct construction with an error_code (no builder)");
  weqeqq::error::PrintError(MakeDirectCodedError(), stdout);

  Section("what() stays plain & stable (good for logs)");
  std::printf("%s\n", config.what());

  Section("Format() returns the rendered string for a custom console");
  weqeqq::error::Console console;
  console.no_color = false;
  std::printf("%s\n", config.Format(console).c_str());

  return 0;
}
