#pragma once

#include <weqeqq/error/error.h>

#include <cstdio>
#include <string>

namespace weqeqq::error {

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
