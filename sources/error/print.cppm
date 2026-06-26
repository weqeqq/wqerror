module;

#include <cstdio>
#include <string>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

export module weqeqq.error:print;

import :error;

export namespace weqeqq::error {

[[nodiscard]] inline bool StreamIsTerminal(std::FILE* stream) noexcept {
#if defined(__unix__) || defined(__APPLE__)
  if (stream == nullptr) {
    return false;
  }
  const int fd = ::fileno(stream);
  return fd >= 0 && ::isatty(fd) != 0;
#else
  (void)stream;
  return false;
#endif
}

inline void PrintError(const Error& error, const Console& console,
                       DiagnosticOptions options = {}) {
  std::string rendered = error.Format(console, options);
  rendered.push_back('\n');
  std::FILE* stream = console.file != nullptr ? console.file : stderr;
  std::fwrite(rendered.data(), 1, rendered.size(), stream);
  std::fflush(stream);
}

inline void PrintError(const Error& error, std::FILE* stream = stderr,
                       DiagnosticOptions options = {}) {
  if (stream == nullptr) {
    stream = stderr;
  }
  Console console;
  console.file = stream;
  if (!StreamIsTerminal(stream)) {
    console.no_color = true;
  }
  PrintError(error, console, options);
}

}
