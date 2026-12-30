#include "monitors.h"
#import <AppKit/AppKit.h>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace appwindows::macos {
namespace {
int checked(CGFloat x) {
  if (!std::isfinite(static_cast<double>(x)) || x < std::numeric_limits<int>::min() || x > std::numeric_limits<int>::max())
    throw std::overflow_error("Monitor geometry is outside integer range");
  return static_cast<int>(x);
}
}
std::vector<core::Monitor> MonitorsMacOS::get_all_monitors() const {
  @autoreleasepool {
    NSArray<NSScreen*>* screens = [NSScreen screens];
    if (!screens.count) throw std::runtime_error("No screens are available");
    NSRect primary = screens[0].frame;
    CGFloat primary_top = NSMaxY(primary);
    std::vector<core::Monitor> result;
    result.reserve(screens.count);
    for (NSScreen* screen in screens) {
      NSRect frame = screen.frame, visible = screen.visibleFrame;
      result.push_back({
        core::AbsolutePoint(checked(NSMinX(frame)-NSMinX(primary)), checked(primary_top-NSMaxY(frame))),
        core::AbsoluteSize(checked(NSWidth(frame)), checked(NSHeight(frame))),
        core::AbsolutePoint(checked(NSMinX(visible)-NSMinX(primary)), checked(primary_top-NSMaxY(visible))),
        core::AbsoluteSize(checked(NSWidth(visible)), checked(NSHeight(visible)))});
    }
    return result;
  }
}
}
