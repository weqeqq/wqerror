# wqerror

`wqerror` is a header-only C++23 library for structured errors with predictable
plain-text rendering and terminal-friendly pretty printing.

The public API lives in `headers/weqeqq/error.h`:

```cpp
#include <weqeqq/error.h>
```

## Features

- Header-only distribution with no library binary to link.
- Generic `Error` values with title, optional `std::error_code`, fields,
  details, and hints.
- `TypedError<Enum>` support for domain-specific error enums that integrate
  with `std::error_code`.
- Builders that capture `std::source_location` at the construction site.
- Deterministic plain and pretty renderers with optional ANSI color.
- `PrintError()` helper for terminal output.

## Build

### Prerequisites

- C++23 compiler
- Meson + Ninja
- GoogleTest only when building the test suite

### Configure and compile

```sh
meson setup build --buildtype=release
meson compile -C build
```

### Tests

```sh
meson setup build-test --buildtype=debug -Dtests=enabled
meson compile -C build-test
meson test -C build-test --print-errorlogs
```

`-Dtests=enabled` requires GoogleTest to be available. `-Dtests=auto` is the
default and only builds tests when the dependency can be found.

### Install

Installation is opt-in:

```sh
meson setup build-install --buildtype=release -Dinstall=enabled
meson compile -C build-install
meson install -C build-install
```

This installs the public headers and the `wqerror.pc` file for `pkg-config`.

### pkg-config

After installation:

```sh
pkg-config --cflags wqerror
```

### Meson subproject

```meson
wqerror_dep = dependency('wqerror', fallback: ['wqerror', 'wqerror_dep'])
```

### Nix

The repository includes `flake.nix` and `flake.lock`. Intended entry points:

```sh
nix build
nix flake check
nix develop
```

## Quick Start

### Generic structured error

```cpp
#include <weqeqq/error.h>

#include <system_error>

int main() {
  const auto error =
      weqeqq::error::ErrorBuilder("missing configuration file")
          .Code(std::make_error_code(std::errc::no_such_file_or_directory))
          .Field("path", "/tmp/app.toml")
          .Details("The requested configuration file could not be opened.")
          .Hint("Create the file or pass an explicit --config path.")
          .Build();

  weqeqq::error::PrintError(error, weqeqq::error::ColorPrinting::kNever);
  return error.Code() ==
                 std::make_error_code(std::errc::no_such_file_or_directory)
             ? 0
             : 1;
}
```

### Typed domain error

```cpp
#include <weqeqq/error.h>

#include <cstdint>
#include <system_error>

namespace demo {

enum class ErrorCode {
  kReadOutOfBounds = 1,
};

}  // namespace demo

namespace std {

template <>
struct is_error_code_enum<demo::ErrorCode> : true_type {};

}  // namespace std

namespace demo {

class ErrorCategory final : public std::error_category {
 public:
  const char* name() const noexcept override { return "demo"; }

  std::string message(int value) const override {
    switch (static_cast<ErrorCode>(value)) {
      case ErrorCode::kReadOutOfBounds:
        return "read out of bounds";
    }

    return "unknown demo error";
  }
};

inline const std::error_category& GetErrorCategory() noexcept {
  static const ErrorCategory category;
  return category;
}

inline std::error_code make_error_code(ErrorCode code) noexcept {
  return {static_cast<int>(code), GetErrorCategory()};
}

}  // namespace demo

int main() {
  const auto error = weqeqq::error::TypedErrorBuilder(
                         demo::ErrorCode::kReadOutOfBounds,
                         "read out of bounds")
                         .Field("requested", 64)
                         .Field("remaining", 12)
                         .Details("Attempted to read beyond available data.")
                         .Hint("Validate block sizes before decoding.")
                         .Build();

  weqeqq::error::PrintError(error, weqeqq::error::ColorPrinting::kNever);
  return error.TypedCode() == demo::ErrorCode::kReadOutOfBounds ? 0 : 1;
}
```

## Rendering Notes

- `error.what()` returns stable plain text with no ANSI escape sequences.
- `error.Pretty(...)` returns the pretty formatted string.
- `PrintError(...)` writes pretty output, appends a newline, and flushes the
  target stream.
- `ColorPrinting::kAuto` honors `NO_COLOR`.
- On Unix-like systems, automatic color is enabled only for tty streams.
- On non-Unix platforms, the current implementation falls back to plain output
  for `kAuto`.

## API Notes

- `Field` values are formatted with `std::format`; custom types must provide a
  formatter when passed to `Field(name, value)`.
- Builders preserve field insertion order.
- `FindField(name)` returns the first matching field or `nullptr`.
- `TypedError<Enum>` requires `Enum` to be recognized by
  `std::is_error_code_enum` and convertible through `make_error_code(Enum)`.
- The `weqeqq/error/internal/*` headers are implementation details, not stable
  user-facing API.

## More Documentation

- [docs/api.md](docs/api.md) detailed API and usage guide

