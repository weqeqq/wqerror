/**
 * @file
 * @brief Internal terminal capability helpers for the inline wqerror
 * implementation.
 *
 * This header is an implementation detail and is not part of the supported
 * user-facing API.
 */

#pragma once

#include <weqeqq/error/color_mode.h>

#include <cstdio>
#include <cstdlib>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace weqeqq::error::internal {

[[nodiscard]] inline bool IsNoColorEnabled() noexcept {
  return std::getenv("NO_COLOR") != nullptr;
}

[[nodiscard]] inline bool IsTerminal(FILE* stream) noexcept {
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
                                         FILE* stream = stderr) noexcept {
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

}  // namespace weqeqq::error::internal
