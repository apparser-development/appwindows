#include "displays.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "window.h"
#include "../core/exceptions/not_implemented.h"

namespace appwindows::macos {
namespace {

int checked_int(CGFloat value) {
  const double number = static_cast<double>(value);
  if (!std::isfinite(number) ||
      number < static_cast<double>(std::numeric_limits<int>::min()) ||
      number > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::overflow_error("Display geometry is outside integer range");
  }
  return static_cast<int>(value);
}

}  // namespace

core::Display DisplaysMacOS::get_display(const core::Window& window) const {
  if (dynamic_cast<const WindowMacOS*>(&window) == nullptr) {
    throw std::invalid_argument("Window is not a macOS window");
  }

  @autoreleasepool {
    NSArray<NSScreen*>* screens = [NSScreen screens];
    if (screens.count == 0) {
      throw std::runtime_error("No screens are available");
    }

    const NSRect primary = screens[0].frame;
    const CGFloat primary_top = NSMaxY(primary);
    CGFloat left = std::numeric_limits<CGFloat>::infinity();
    CGFloat bottom = std::numeric_limits<CGFloat>::infinity();
    CGFloat right = -std::numeric_limits<CGFloat>::infinity();
    CGFloat top = -std::numeric_limits<CGFloat>::infinity();

    for (NSScreen* screen in screens) {
      const NSRect visible = screen.visibleFrame;
      left = std::min(left, NSMinX(visible));
      bottom = std::min(bottom, NSMinY(visible));
      right = std::max(right, NSMaxX(visible));
      top = std::max(top, NSMaxY(visible));
    }

    if (!(right > left) || !(top > bottom)) {
      throw std::runtime_error("Display work area has invalid dimensions");
    }
    return {std::nullopt,
            core::AbsolutePoint(checked_int(left - NSMinX(primary)), checked_int(primary_top - top)),
            core::AbsoluteSize(checked_int(right - left), checked_int(top - bottom))};
  }
}

std::vector<std::string> DisplaysMacOS::get_desktop_ids() const {
  throw core::exceptions::NotImplementedException(
      "Listing macOS desktop (Space) identifiers is not implemented");
}

void DisplaysMacOS::move_window_to_desktop(const core::Window&,
                                           const std::string&) const {
  throw core::exceptions::NotImplementedException(
      "Moving a window to a macOS desktop (Space) is not implemented");
}

}  // namespace appwindows::macos
