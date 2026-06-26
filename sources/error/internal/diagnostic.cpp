module;

#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

module weqeqq.error;

import :error;
import :field;
import :render;
import :trace;
import :internal.plain;

import weqeqq.terminal;

namespace weqeqq::error {

std::string RenderDiagnostic(const Error& error, const Console& console,
                             DiagnosticOptions options) {
  namespace tt = weqeqq::terminal;
  using tt::Renderable;
  using tt::Style;
  using tt::Text;

  tt::Console terminal;
  terminal.no_color = console.no_color;
  if (console.file != nullptr) {
    terminal.file = console.file;
  }

  const Style title_style = Style::Parse("bold");
  const Style head_style = Style::Parse("bold red");
  const Style gutter_style = Style::Parse("dim");
  const Style path_style = Style::Parse("cyan");
  const Style label_style = Style::Parse("dim");
  const Style help_style = Style::Parse("bold green");
  const Style note_style = Style::Parse("bold cyan");
  const Style cause_style = Style::Parse("bold red");

  const int detected = console.width > 0 ? console.width : terminal.width;
  const int width = std::max(detected, 40);

  tt::Group body;
  const auto add = [&](Text line) { body.Add(Renderable(std::move(line))); };

  {
    Text line;
    line.Append("error: ", head_style);
    line.Append(std::string(error.Title()), title_style);
    add(std::move(line));
  }

  {
    Text line;
    line.Append("  \xe2\x94\x8c\xe2\x94\x80 ", gutter_style);
    line.Append(std::format("{}:{}:{}",
                            Basename(error.Location().file_name()),
                            error.Location().line(),
                            error.Location().column()),
                path_style);
    line.Append(std::format(" \xc2\xb7 {}", error.Location().function_name()),
                gutter_style);
    add(std::move(line));
  }

  const bool has_body = error.HasCode() || !error.Fields().empty();
  const auto gutter_line = [&] {
    Text line;
    line.Append("  \xe2\x94\x82", gutter_style);
    add(std::move(line));
  };

  if (has_body) {
    gutter_line();
    std::size_t max_name = error.HasCode() ? 4 : 0;
    for (const auto& field : error.Fields()) {
      max_name = std::max(max_name, field.name.size());
    }
    const auto body_row = [&](std::string_view name, std::string value,
                              const Style& value_style) {
      const std::string pad(max_name - name.size(), ' ');
      const std::size_t prefix_cols = 4 + max_name + 2;
      const auto wrapped =
          WrapText(value, static_cast<std::size_t>(width) - prefix_cols);
      Text line;
      line.Append("  \xe2\x94\x82 ", gutter_style);
      line.Append(std::string(name) + pad, label_style);
      line.Append("  ");
      line.Append(wrapped.empty() ? std::string{} : wrapped[0], value_style);
      add(std::move(line));
      for (std::size_t i = 1; i < wrapped.size(); ++i) {
        Text cont;
        cont.Append("  \xe2\x94\x82 ", gutter_style);
        cont.Append(std::string(prefix_cols - 4, ' '));
        cont.Append(wrapped[i], value_style);
        add(std::move(cont));
      }
    };

    if (error.HasCode()) {
      body_row("code", PlainCodeValue(error), Style::Parse("yellow"));
    }
    for (const auto& field : error.Fields()) {
      body_row(field.name, field.value, Style{});
    }
  }

  const auto marker_block = [&](std::string_view marker, const Style& mstyle,
                                std::string_view text) {
    const std::string prefix = std::format("  = {}: ", marker);
    const std::size_t prefix_cols = prefix.size();
    const auto wrapped =
        WrapText(text, static_cast<std::size_t>(width) - prefix_cols);
    Text line;
    line.Append("  \xe2\x95\x90 ", gutter_style);
    line.Append(std::format("{}: ", marker), mstyle);
    line.Append(wrapped.empty() ? std::string{} : wrapped[0]);
    add(std::move(line));
    for (std::size_t i = 1; i < wrapped.size(); ++i) {
      Text cont;
      cont.Append(std::string(prefix_cols, ' '));
      cont.Append(wrapped[i]);
      add(std::move(cont));
    }
  };

  if (has_body && (!error.Hint().empty() || !error.Details().empty() ||
                   error.HasCause())) {
    gutter_line();
  }
  if (!error.Hint().empty()) {
    marker_block("help", help_style, error.Hint());
  }
  if (!error.Details().empty()) {
    marker_block("note", note_style, error.Details());
  }

  for (const Error* cause = error.Cause(); cause != nullptr;
       cause = cause->Cause()) {
    const std::string content = std::format(
        "{} ({}:{})", cause->Title(),
        Basename(cause->Location().file_name()), cause->Location().line());
    const std::size_t prefix_cols = 15;
    const auto wrapped =
        WrapText(content, static_cast<std::size_t>(width) - prefix_cols);
    Text line;
    line.Append("  \xe2\xa4\xb7 ", cause_style);
    line.Append("caused by: ", cause_style);
    line.Append(wrapped.empty() ? std::string{} : wrapped[0]);
    add(std::move(line));
    for (std::size_t i = 1; i < wrapped.size(); ++i) {
      Text cont;
      cont.Append(std::string(prefix_cols, ' '));
      cont.Append(wrapped[i]);
      add(std::move(cont));
    }
  }

  if (error.HasTrace()) {
    add(Text(""));
    {
      Text line;
      line.Append("  stack backtrace:", label_style);
      add(std::move(line));
    }
    const auto frames = DisplayFrames(error);
    const int limit = options.full_trace
                          ? static_cast<int>(frames.size())
                          : std::min<int>(options.max_frames,
                                          static_cast<int>(frames.size()));
    for (int i = 0; i < limit; ++i) {
      const auto& frame = frames[static_cast<std::size_t>(i)];
      Text line;
      line.Append(std::format("    {:>2}: ", i), label_style);
      line.Append(frame.description);
      if (!frame.file.empty()) {
        line.Append(std::format("  {}:{}", Basename(frame.file), frame.line),
                    gutter_style);
      }
      add(std::move(line));
    }
    if (limit < static_cast<int>(frames.size())) {
      Text more;
      more.Append(
          std::format("    \xe2\x80\xa6 {} more frames",
                      static_cast<int>(frames.size()) - limit),
          gutter_style);
      add(std::move(more));
    }
  }

  terminal.width = width;
  std::string out = terminal.RenderToString(Renderable(std::move(body)));
  if (!out.empty() && out.back() == '\n') {
    out.pop_back();
  }
  return out;
}

}
