# wqerror API Guide

`wqerror` provides structured error objects that can be rendered as stable
plain text, formatted for terminal output, or extended with domain-specific
typed error codes.

## Public Entry Points

Preferred include:

```cpp
#include <weqeqq/error.h>
```

Available public headers:

- `weqeqq/error.h` umbrella include for the full public API
- `weqeqq/error/color_mode.h`
- `weqeqq/error/error.h`
- `weqeqq/error/error_builder.h`
- `weqeqq/error/field.h`
- `weqeqq/error/print.h`
- `weqeqq/error/typed_error.h`
- `weqeqq/error/typed_error_builder.h`

`weqeqq/error/internal/*` is installed only to support the inline
implementation. Treat it as internal and unstable.

## Core Model

### `Field`

`Field` stores one named value in rendered output:

- `name` is the label shown in the context block
- `value` is stored as a string

Constructors support:

- explicit string name + string value
- explicit string-like name + string value
- string name + arbitrary value formattable with `std::format`

This makes `Field("offset", 128)` valid for built-in types and custom types
with a formatter specialization.

### `ErrorInfo`

`ErrorInfo` is the aggregate payload used to construct `Error` and
`TypedError<Enum>`. It contains:

- `title`
- `fields`
- `details`
- `hint`
- `location`

Use it directly when subclassing `TypedError<Enum>`. Most callers should prefer
the builders.

### `Error`

`Error` derives from `std::exception` and stores:

- a title
- an optional `std::error_code`
- ordered context fields
- optional details and hint text
- a `std::source_location`

Useful accessors:

- `Code()` returns the stored `std::error_code`
- `HasCode()` reports whether a code was provided
- `Fields()` returns the fields in insertion order
- `FindField(name)` returns the first matching field or `nullptr`
- `Location()` returns the captured source location

`what()` returns the plain renderer output. This string is deterministic and
contains no ANSI escape sequences.

### `TypedError<Enum>`

`TypedError<Enum>` extends `Error` with a strongly typed enum value:

- `TypedCode()` returns the original enum
- `Code()` still exposes the converted `std::error_code`

The enum must satisfy the `ErrorCodeEnum` concept:

- it is an enum type
- `std::is_error_code_enum_v<Enum>` is `true`
- `make_error_code(Enum)` returns something convertible to `std::error_code`

## Builders

### `ErrorBuilder`

`ErrorBuilder` is the main way to construct a generic `Error`:

```cpp
const auto error =
    weqeqq::error::ErrorBuilder("missing file")
        .Code(std::make_error_code(std::errc::no_such_file_or_directory))
        .Field("path", "/tmp/app.toml")
        .Details("The requested configuration file could not be opened.")
        .Hint("Create the file or pass an explicit --config path.")
        .Build();
```

Behavior:

- the constructor captures `std::source_location` immediately
- `Field(...)` appends to the field list
- `Code(...)`, `Details(...)`, and `Hint(...)` overwrite the previous value
- `Build() const &` copies the accumulated builder state
- `Build() &&` moves the accumulated builder state

### `TypedErrorBuilder<Enum>`

`TypedErrorBuilder<Enum>` behaves like `ErrorBuilder`, but also stores a typed
enum code and returns `TypedError<Enum>`.

Class template argument deduction is available:

```cpp
const auto error = weqeqq::error::TypedErrorBuilder(
                       demo::ErrorCode::kReadOutOfBounds,
                       "read out of bounds")
                       .Field("requested", 64)
                       .Build();
```

`Build() const &` copies builder state. `Build() &&` moves builder state.

## Custom Typed Errors

To integrate a domain-specific enum:

1. Define the enum.
2. Specialize `std::is_error_code_enum<Enum>`.
3. Provide `make_error_code(Enum)`.
4. Use `TypedErrorBuilder<Enum>` or derive from `TypedError<Enum>`.

Minimal example:

```cpp
namespace demo {

enum class ErrorCode {
  kInvalidSignature = 1,
  kUnsupportedColorMode = 2,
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
      case ErrorCode::kInvalidSignature:
        return "invalid signature";
      case ErrorCode::kUnsupportedColorMode:
        return "unsupported color mode";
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

class Error : public weqeqq::error::TypedError<ErrorCode> {
 public:
  using weqeqq::error::TypedError<ErrorCode>::TypedError;
};

}  // namespace demo
```

## Rendering

### Plain rendering

`error.what()` uses the plain renderer and includes:

- `error: <title>`
- source file, line, and column
- function name
- optional code section
- optional context section
- optional details section
- optional hint section

The output is stable and does not depend on terminal capabilities.

### Pretty rendering

`error.Pretty(mode)` returns a formatted string with box-drawing characters and
optional ANSI styling.

`ColorPrinting` modes:

- `kNever`: never emit ANSI color
- `kAlways`: always emit ANSI color
- `kAuto`: decide automatically

Important nuance:

- `Error::Pretty(ColorPrinting::kAuto)` checks whether color should be used for
  `stderr`
- `PrintError(error, ColorPrinting::kAuto, stream)` checks the actual target
  stream

### `PrintError`

`PrintError`:

- renders the pretty form
- appends a trailing newline
- writes to the supplied `FILE*`
- flushes the stream
- falls back to `stderr` when `stream == nullptr`

### Automatic color policy

Current automatic color behavior:

- `NO_COLOR` disables `kAuto`
- on Unix-like systems, `kAuto` uses `isatty(fileno(stream))`
- on non-Unix platforms, the current implementation returns plain output for
  `kAuto`
- `kAlways` ignores `NO_COLOR`

## Observable Guarantees

These behaviors are already part of the current implementation contract:

- fields are rendered in insertion order
- `FindField(name)` returns the first match
- builder-created errors use the builder construction site as the captured
  source location
- long field/details/hint text wraps deterministically against a fixed width,
  not the current terminal size
- pretty rendering with `kNever` is stable text with no ANSI escapes

## Build And Integration Notes

- The library is header-only, so consumers only need the include path.
- Meson exposes the dependency name `wqerror`.
- Installation is guarded by `-Dinstall=enabled`.
- Tests are controlled by `-Dtests=<auto|enabled|disabled>`.
- The repository includes `flake.nix` and `flake.lock` for Nix users.
