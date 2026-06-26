module;

#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

export module weqeqq.error:internal.plain;

import :error;
import :field;
import :render;
import :trace;

export namespace weqeqq::error {

[[nodiscard]] std::string PlainCodeValue(const Error& error);
[[nodiscard]] std::vector<TraceFrame> DisplayFrames(const Error& error);

}

namespace weqeqq::error {

std::string PlainCodeValue(const Error& error) {
  std::string out = RenderCodeValue(error.Code());
  const std::string message = error.Code().message();
  if (!message.empty()) {
    out += std::format(" ({})", message);
  }
  return out;
}

std::vector<TraceFrame> DisplayFrames(const Error& error) {
  std::vector<TraceFrame> frames = error.StackTrace().Frames();
  std::size_t skip = 0;
  while (skip < frames.size() &&
         frames[skip].description.find("weqeqq::error::") !=
             std::string::npos) {
    ++skip;
  }
  frames.erase(frames.begin(),
               frames.begin() + static_cast<std::ptrdiff_t>(skip));

  for (std::size_t i = 0; i < frames.size(); ++i) {
    if (frames[i].description == "main") {
      frames.resize(i + 1);
      break;
    }
  }
  return frames;
}

std::string RenderPlain(const Error& error) {
  std::string out;
  out.reserve(256);

  AppendLine(out, std::format("error: {}", error.Title()));
  AppendLine(out,
             std::format("  at {}:{}:{} in {}",
                         Basename(error.Location().file_name()),
                         error.Location().line(), error.Location().column(),
                         error.Location().function_name()));

  if (error.HasCode()) {
    AppendLine(out, std::format("  code: {}", PlainCodeValue(error)));
  }

  if (!error.Fields().empty()) {
    AppendLine(out, "  context:");
    std::size_t max_name = 0;
    for (const auto& field : error.Fields()) {
      max_name = std::max(max_name, field.name.size());
    }
    const std::string indent(max_name + 7, ' ');
    for (const auto& field : error.Fields()) {
      const std::string prefix =
          std::format("    {:<{}} = ", field.name, max_name);
      const auto wrapped = WrapText(field.value, kWrapWidth - prefix.size());
      AppendLine(out, std::format("{}{}", prefix,
                                  wrapped.empty() ? std::string{} : wrapped[0]));
      for (std::size_t i = 1; i < wrapped.size(); ++i) {
        AppendLine(out, std::format("{}{}", indent, wrapped[i]));
      }
    }
  }

  if (!error.Hint().empty()) {
    const std::string prefix = "  help: ";
    const auto wrapped = WrapText(error.Hint(), kWrapWidth - prefix.size());
    AppendLine(out, std::format("{}{}", prefix,
                                wrapped.empty() ? std::string{} : wrapped[0]));
    for (std::size_t i = 1; i < wrapped.size(); ++i) {
      AppendLine(out, std::format("        {}", wrapped[i]));
    }
  }

  if (!error.Details().empty()) {
    const std::string prefix = "  note: ";
    const auto wrapped = WrapText(error.Details(), kWrapWidth - prefix.size());
    AppendLine(out, std::format("{}{}", prefix,
                                wrapped.empty() ? std::string{} : wrapped[0]));
    for (std::size_t i = 1; i < wrapped.size(); ++i) {
      AppendLine(out, std::format("        {}", wrapped[i]));
    }
  }

  for (const Error* cause = error.Cause(); cause != nullptr;
       cause = cause->Cause()) {
    AppendLine(out, std::format("  caused by: {} ({}:{})", cause->Title(),
                                Basename(cause->Location().file_name()),
                                cause->Location().line()));
  }

  if (error.HasTrace()) {
    out.push_back('\n');
    AppendLine(out, "  stack backtrace:");
    const auto frames = DisplayFrames(error);
    int index = 0;
    for (const auto& frame : frames) {
      const std::string where =
          frame.file.empty()
              ? std::string{}
              : std::format(" at {}:{}", Basename(frame.file), frame.line);
      AppendLine(out, std::format("    {:>2}: {}{}", index, frame.description,
                                  where));
      ++index;
    }
  }

  if (!out.empty() && out.back() == '\n') {
    out.pop_back();
  }
  return out;
}

}
