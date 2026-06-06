
module;

#include <cstdio>
#include <cstdlib>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

export module weqeqq.error:terminal;

import :color_printing;
import std;

export namespace weqeqq::error {

[[nodiscard]] inline bool IsNoColorEnabled() noexcept {
  return std::getenv("NO_COLOR") != nullptr;
}

[[nodiscard]] inline bool IsTerminal(std::FILE* stream) noexcept {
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

[[nodiscard]] inline bool ShouldUseColor(ColorPrinting mode,
                                         std::FILE* stream = stderr) noexcept {
  switch (mode) {
    case ColorPrinting::kNever:
      return false;
    case ColorPrinting::kAlways:
      return true;
    case ColorPrinting::kAuto:
      return !IsNoColorEnabled() && IsTerminal(stream);
  }

  return false;
}

}  // namespace weqeqq::error
