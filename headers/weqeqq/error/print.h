/**
 * @file
 * @brief Stream-based pretty printing helpers for structured errors.
 */

#pragma once

#include <weqeqq/error/error.h>

#include <cstdio>
#include <string>

namespace weqeqq::error {

/**
 * @brief Writes the pretty-rendered form of an error to a C stream.
 * @param error Error to render.
 * @param mode Color handling policy.
 * @param stream Target stream. `nullptr` falls back to `stderr`.
 *
 * `PrintError()` appends a trailing newline and flushes the target stream.
 * When `mode` is `ColorPrinting::kAuto`, color detection uses the supplied
 * stream after the `nullptr` fallback has been applied.
 */
inline void PrintError(const Error& error,
                       ColorPrinting mode = ColorPrinting::kAuto,
                       FILE* stream = stderr) {
  if (stream == nullptr) {
    stream = stderr;
  }

  std::string rendered =
      internal::RenderPretty(error, internal::ShouldUseColor(mode, stream));
  rendered.push_back('\n');
  std::fwrite(rendered.data(), 1, rendered.size(), stream);
  std::fflush(stream);
}

}  // namespace weqeqq::error
