/**
 * @file
 * @brief Color selection controls for pretty error rendering.
 */

#pragma once

namespace weqeqq::error {

/**
 * @brief Controls whether pretty-rendered output may contain ANSI color.
 *
 * `kAuto` honors `NO_COLOR`. On Unix-like systems it enables color only for
 * terminal streams. On non-Unix platforms the current implementation falls
 * back to plain output for automatic mode.
 */
enum class ColorPrinting {
  kNever,   /**< Never emit ANSI color sequences. */
  kAuto,    /**< Enable color only when automatic detection allows it. */
  kAlways,  /**< Always emit ANSI color sequences. */
};

}  // namespace weqeqq::error
