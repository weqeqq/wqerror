/**
 * @file
 * @brief Internal rendering helpers used by the inline wqerror implementation.
 *
 * This header is an implementation detail and is not part of the supported
 * user-facing API.
 */

#pragma once

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace weqeqq::error {
class Error;
struct Field;
}  // namespace weqeqq::error

namespace weqeqq::error::internal {

inline constexpr std::size_t kWrapWidth = 88;

struct Theme {
  bool color = false;

  [[nodiscard]] std::string_view Border() const noexcept {
    return color ? "\033[2;37m" : "";
  }

  [[nodiscard]] std::string_view Badge() const noexcept {
    return color ? "\033[1;97;41m" : "";
  }

  [[nodiscard]] std::string_view Title() const noexcept {
    return color ? "\033[1m" : "";
  }

  [[nodiscard]] std::string_view Meta() const noexcept {
    return color ? "\033[2;37m" : "";
  }

  [[nodiscard]] std::string_view Section() const noexcept {
    return color ? "\033[2;37m" : "";
  }

  [[nodiscard]] std::string_view Code() const noexcept {
    return color ? "\033[33m" : "";
  }

  [[nodiscard]] std::string_view FieldName() const noexcept {
    return color ? "\033[1;36m" : "";
  }

  [[nodiscard]] std::string_view Separator() const noexcept {
    return color ? "\033[2;37m" : "";
  }

  [[nodiscard]] std::string_view Reset() const noexcept {
    return color ? "\033[0m" : "";
  }
};

[[nodiscard]] inline std::string_view Basename(std::string_view path) noexcept {
  const std::size_t pos = path.find_last_of("/\\");
  if (pos == std::string_view::npos) {
    return path;
  }
  return path.substr(pos + 1);
}

[[nodiscard]] inline std::string RenderCodeValue(const std::error_code& code) {
  const std::string_view category_name = code.category().name();
  if (category_name.empty()) {
    return std::format("{}", code.value());
  }
  return std::format("{}:{}", category_name, code.value());
}

[[nodiscard]] inline std::vector<std::string> WrapParagraph(
    std::string_view text, std::size_t width) {
  if (width == 0) {
    return {std::string(text)};
  }

  std::vector<std::string> lines;
  std::size_t start = 0;

  while (start < text.size()) {
    const std::size_t remaining = text.size() - start;
    if (remaining <= width) {
      lines.emplace_back(text.substr(start));
      break;
    }

    std::size_t break_pos = start + width;
    const std::size_t whitespace_pos = text.find_last_of(" \t", break_pos);
    if (whitespace_pos != std::string_view::npos && whitespace_pos >= start) {
      break_pos = whitespace_pos;
      while (break_pos > start &&
             (text[break_pos - 1] == ' ' || text[break_pos - 1] == '\t')) {
        --break_pos;
      }
      if (break_pos == start) {
        break_pos = start + width;
      }
    }

    lines.emplace_back(text.substr(start, break_pos - start));
    start = break_pos;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t')) {
      ++start;
    }
  }

  if (lines.empty()) {
    lines.emplace_back();
  }

  return lines;
}

[[nodiscard]] inline std::vector<std::string> WrapText(std::string_view text,
                                                       std::size_t width) {
  std::vector<std::string> lines;
  std::size_t start = 0;

  while (start <= text.size()) {
    const std::size_t end = text.find('\n', start);
    const std::string_view line = end == std::string_view::npos
                                      ? text.substr(start)
                                      : text.substr(start, end - start);

    auto wrapped = WrapParagraph(line, width);
    lines.insert(lines.end(), std::make_move_iterator(wrapped.begin()),
                 std::make_move_iterator(wrapped.end()));

    if (end == std::string_view::npos) {
      break;
    }

    if (end + 1 == text.size()) {
      lines.emplace_back();
      break;
    }

    start = end + 1;
  }

  if (lines.empty()) {
    lines.emplace_back();
  }

  return lines;
}

inline void AppendLine(std::string& out, std::string_view line) {
  out.append(line);
  out.push_back('\n');
}

[[nodiscard]] inline std::string Styled(const Theme& theme,
                                        std::string_view style,
                                        std::string_view text) {
  if (!theme.color || text.empty()) {
    return std::string(text);
  }
  std::string out;
  out.reserve(style.size() + text.size() + theme.Reset().size());
  out.append(style);
  out.append(text);
  out.append(theme.Reset());
  return out;
}

inline void AppendPrettyMeta(std::string& out, const Theme& theme,
                             std::string_view label, std::string_view value) {
  const std::string prefix = std::format(
      "{}│{}  {}{}{} {}{}", theme.Border(), theme.Reset(), theme.Meta(), label,
      theme.Reset(), theme.Meta(), theme.Reset());
  const std::string continuation =
      std::format("{}│{}     ", theme.Border(), theme.Reset());
  const auto lines = WrapText(value, kWrapWidth - (4 + label.size() + 1));
  if (lines.empty()) {
    AppendLine(out, prefix);
    return;
  }

  AppendLine(out, std::format("{}{}{}{}", prefix, theme.Meta(), lines.front(),
                              theme.Reset()));
  for (std::size_t i = 1; i < lines.size(); ++i) {
    AppendLine(out, std::format("{}{}{}{}", continuation, theme.Meta(),
                                lines[i], theme.Reset()));
  }
}

inline void AppendPrettyBlank(std::string& out, const Theme& theme) {
  AppendLine(out, std::format("{}│{}", theme.Border(), theme.Reset()));
}

inline void AppendPrettySectionHeader(std::string& out, const Theme& theme,
                                      std::string_view title) {
  AppendLine(out, std::format("{}├─{} {}{}{}", theme.Border(), theme.Reset(),
                              theme.Section(), title, theme.Reset()));
}

inline void AppendPrettyBody(std::string& out, const Theme& theme,
                             std::string_view text,
                             std::string_view style = "") {
  const std::string prefix =
      std::format("{}│{}  ", theme.Border(), theme.Reset());
  const auto lines = WrapText(text, kWrapWidth - 4);
  for (const auto& line : lines) {
    if (theme.color && !style.empty()) {
      AppendLine(out,
                 std::format("{}{}{}{}", prefix, style, line, theme.Reset()));
    } else {
      AppendLine(out, std::format("{}{}", prefix, line));
    }
  }
}

[[nodiscard]] inline std::string RenderPlain(const Error& error);
[[nodiscard]] inline std::string RenderPretty(const Error& error,
                                              bool use_color);

}  // namespace weqeqq::error::internal
