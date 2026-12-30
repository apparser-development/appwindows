#include "finder.h"

#include <memory>
#include <vector>

#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#import <Accessibility/Accessibility.h>

#include "../core/core.h"

#include "window.h"

namespace appwindows::macos {

FinderMacOS::FinderMacOS() = default;

std::vector<std::shared_ptr<core::Window>> FinderMacOS::get_all_windows() const {
  std::vector<std::shared_ptr<core::Window>> windows;
  NSArray* running_apps = [[NSWorkspace sharedWorkspace] runningApplications];
  for (NSRunningApplication* app in running_apps) {
    pid_t pid = [app processIdentifier];
    AXUIElementRef app_ref = AXUIElementCreateApplication(pid);
    if (!app_ref) continue;
    CFTypeRef window_array_ref = nullptr;
    AXError error = AXUIElementCopyAttributeValue(app_ref, CFSTR("AXWindows"), 
                                                  &window_array_ref);
    if (error != kAXErrorSuccess || !window_array_ref) {
      CFRelease(app_ref);
      continue;
    }
    CFArrayRef window_array = reinterpret_cast<CFArrayRef>(window_array_ref);
    CFIndex window_count = CFArrayGetCount(window_array);
    for (CFIndex i = 0; i < window_count; ++i) {
      AXUIElementRef window_ref = reinterpret_cast<AXUIElementRef>(
          const_cast<void*>(CFArrayGetValueAtIndex(window_array, i)));
      CFRetain(window_ref);
      auto window = std::make_shared<WindowMacOS>(window_ref);
      windows.push_back(window);
    }
    CFRelease(window_array_ref);
    CFRelease(app_ref);
  }
  return windows;
}

std::unique_ptr<std::string> FinderMacOS::get_os() const {
  return std::make_unique<std::string>("macos::aqua");
}

std::shared_ptr<core::Window> FinderMacOS::get_active_window() const {
  NSRunningApplication* app = [[NSWorkspace sharedWorkspace] frontmostApplication];
  if (!app) return nullptr;
  AXUIElementRef app_ref = AXUIElementCreateApplication([app processIdentifier]);
  if (!app_ref) return nullptr;
  CFTypeRef focused = nullptr;
  AXError error = AXUIElementCopyAttributeValue(app_ref, kAXFocusedWindowAttribute, &focused);
  CFRelease(app_ref);
  if (error != kAXErrorSuccess || !focused) return nullptr;
  auto* window_ref = reinterpret_cast<AXUIElementRef>(focused);
  auto result = std::make_shared<WindowMacOS>(window_ref);
  CFRelease(focused);
  return result;
}

std::shared_ptr<core::Window> FinderMacOS::get_window_at(
    const core::AbsolutePoint& point) const {
  AXUIElementRef system = AXUIElementCreateSystemWide();
  if (!system) return nullptr;
  AXUIElementRef element = nullptr;
  AXError error = AXUIElementCopyElementAtPosition(
      system, static_cast<Float32>(point.get_x()),
      static_cast<Float32>(point.get_y()), &element);
  CFRelease(system);
  if (error != kAXErrorSuccess || !element) return nullptr;

  AXUIElementRef current = element;
  CFRetain(current);
  CFRelease(element);
  std::shared_ptr<core::Window> result;
  while (current) {
    CFTypeRef role_value = nullptr;
    if (AXUIElementCopyAttributeValue(current, kAXRoleAttribute, &role_value) ==
        kAXErrorSuccess && role_value) {
      const bool is_window = CFEqual(role_value, kAXWindowRole);
      CFRelease(role_value);
      if (is_window) {
        result = std::make_shared<WindowMacOS>(current);
        break;
      }
    }
    AXUIElementRef parent = nullptr;
    if (AXUIElementCopyAttributeValue(current, kAXParentAttribute,
                                      reinterpret_cast<CFTypeRef*>(&parent)) !=
            kAXErrorSuccess || !parent) {
      CFRelease(current);
      current = nullptr;
    } else {
      CFRelease(current);
      current = parent;
    }
  }
  if (current) CFRelease(current);
  return result;
}

}  // namespace appwindows::macos
