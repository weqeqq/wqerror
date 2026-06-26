module;

#include <cstddef>
#include <format>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

export module weqeqq.error:render;

namespace weqeqq::error {

inline constexpr std::size_t kWrapWidth = 88;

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

}
