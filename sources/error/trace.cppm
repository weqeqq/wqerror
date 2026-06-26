module;

#include <cstdint>
#include <string>
#include <vector>

#if defined(__has_include)
#  if __has_include(<stacktrace>)
#    include <stacktrace>
#    define WQERROR_HAS_STACKTRACE 1
#  endif
#endif
#ifndef WQERROR_HAS_STACKTRACE
#  define WQERROR_HAS_STACKTRACE 0
#endif

export module weqeqq.error:trace;

export namespace weqeqq::error {

inline constexpr bool kStacktraceSupported = WQERROR_HAS_STACKTRACE != 0;

struct TraceFrame {
  std::string description;
  std::string file;
  std::uint_least32_t line = 0;
};

class Trace {
 public:
  Trace() = default;

  [[nodiscard]] static Trace Capture() {
#if WQERROR_HAS_STACKTRACE
    Trace trace;
    trace.frames_ = std::stacktrace::current();
    trace.present_ = true;
    return trace;
#else
    return Trace{};
#endif
  }

  [[nodiscard]] bool Present() const noexcept { return present_; }

  [[nodiscard]] bool Empty() const noexcept {
#if WQERROR_HAS_STACKTRACE
    return !present_ || frames_.empty();
#else
    return true;
#endif
  }

  [[nodiscard]] std::vector<TraceFrame> Frames() const {
    std::vector<TraceFrame> out;
#if WQERROR_HAS_STACKTRACE
    out.reserve(frames_.size());
    for (const std::stacktrace_entry& entry : frames_) {
      out.push_back(TraceFrame{
          .description = entry.description(),
          .file = entry.source_file(),
          .line = static_cast<std::uint_least32_t>(entry.source_line()),
      });
    }
#endif
    return out;
  }

 private:
  bool present_ = false;
#if WQERROR_HAS_STACKTRACE
  std::stacktrace frames_;
#endif
};

namespace detail {
[[nodiscard]] inline bool& CaptureTraceFlag() noexcept {
  static bool flag = true;
  return flag;
}
}

inline void SetCaptureTraceByDefault(bool enabled) noexcept {
  detail::CaptureTraceFlag() = enabled;
}

[[nodiscard]] inline bool CaptureTraceByDefault() noexcept {
  return detail::CaptureTraceFlag();
}

}
