#include "bind.h"

#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <limits>

#include "./exceptions/window_does_not_valid.h"
#include "base_finder.h"
#include "base_window.h"
#include "base_desktops.h"
#include "base_monitors.h"
#include "app.h"
#include "platform.h"

namespace py = pybind11;

namespace appwindows::core {

void bind_app(py::module &m) {
  py::class_<App, std::shared_ptr<App>>(m, "App", "A launched application process")
      .def(py::init([](std::string path) { return appwindows::create_app(std::move(path)); }),
           py::arg("path"), "Create an application controller for an executable path.")
      .def(py::init([](const Window &window) {
             const auto pid = window.get_process_id();
             if (!pid || *pid <= 0) throw exceptions::WindowDoesNotValidException();
             return appwindows::create_app(*pid);
           }), py::arg("window"), "Attach an application controller to a window's owner process.")
      .def(py::init([](py::object value) {
             if (py::isinstance<py::bool_>(value) || !py::isinstance<py::int_>(value))
               throw py::type_error("App expects a path, Window, or positive process ID");
             int overflow = 0;
             const auto pid = PyLong_AsLongLongAndOverflow(value.ptr(), &overflow);
             if (overflow || PyErr_Occurred()) {
               PyErr_Clear();
               throw py::value_error("process ID must be between 1 and INT_MAX");
             }
             if (pid <= 0 || pid > std::numeric_limits<int>::max())
               throw py::value_error("process ID must be between 1 and INT_MAX");
             return appwindows::create_app(static_cast<int>(pid));
           }), py::arg("pid"), "Attach an application controller to a process ID.")
      .def("start", &App::start, "Launch the application. Attached controllers cannot start their process.", py::call_guard<py::gil_scoped_release>())
      .def("stop", &App::stop,
           "Request a graceful stop of the controlled root process, then force-stop after a bounded wait if needed.",
           py::call_guard<py::gil_scoped_release>())
      .def("get_windows", &App::get_windows,
           "Get windows owned by the controlled process or its current descendants, enumerated on demand.",
           py::call_guard<py::gil_scoped_release>());
}

void bind_desktops(py::module &m) {
  py::class_<Desktop>(m, "Desktop", "Virtual desktop work area information")
      .def_readonly("desktop_id", &Desktop::desktop_id)
      .def_readonly("work_origin", &Desktop::work_origin)
      .def_readonly("work_size", &Desktop::work_size);
  py::class_<Desktops, std::shared_ptr<Desktops>>(m, "Desktops", "Virtual desktop controls")
      .def("get_desktop", &Desktops::get_desktop,
           "Get the virtual desktop containing a window (current Space on macOS).",
           py::arg("window"))
      .def("get_desktop_ids", &Desktops::get_desktop_ids,
           "Get virtual desktop IDs. Raises NotImplementedError on macOS.");
}

void bind_monitors(py::module &m) {
  py::class_<Monitor>(m, "Monitor", "Monitor geometry and work area")
      .def_readonly("origin", &Monitor::origin)
      .def_readonly("size", &Monitor::size)
      .def_readonly("work_origin", &Monitor::work_origin)
      .def_readonly("work_size", &Monitor::work_size);
  py::class_<Monitors, std::shared_ptr<Monitors>>(m, "Monitors", "Monitor controls")
      .def("get_all_monitors", &Monitors::get_all_monitors,
           "Get monitor geometries in stable platform enumeration order.")
      .def("get_monitor", &Monitors::get_monitor, py::arg("window"),
           "Get the monitor with the largest window intersection. Ties and windows outside all monitors use the monitor ordered first by y, x, width, then height.");
}

void bind_window(py::module &m) {
  py::class_<Window, std::shared_ptr<Window>>(
      m, "Window", "Interface representing an application window")
      .def(
          "get_points",
          [](Window &self) {
            auto points = self.get_points();
            return points ? *points
                          : throw exceptions::WindowDoesNotValidException();
          },
          "Get all points associated with the window\n\n"
          "Returns:\n"
          "    appwindows.geometry.QuadPoints: QuadPoints object with all "
          "points\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "get_title",
          [](const Window &self) {
            const auto title = self.get_title();
            return title ? *title
                         : throw exceptions::WindowDoesNotValidException();
          },
          "Get the window title\n\n"
          "Returns:\n"
          "    str: Window title\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid",
          py::call_guard<py::gil_scoped_release>())
      .def(
          "get_process_id",
          [](const Window &self) {
            const auto process_id = self.get_process_id();
            return process_id ? *process_id
                              : throw exceptions::WindowDoesNotValidException();
          },
          "Get the window process id\n\n"
          "Returns:\n"
          "    int: process id\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "is_valid", [](const Window &self) { return *self.is_valid(); },
          "Is window valid\n\n"
          "Returns:\n"
          "    bool: is valid\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "is_minimized",
          [](const Window &self) -> std::optional<bool> {
            const auto valid = self.is_valid();
            if (!valid || !*valid)
              throw exceptions::WindowDoesNotValidException();
            return self.is_minimized();
          },
          "Get whether the window is minimized. Returns None if the native "
          "window system cannot determine its minimized state. Raises "
          "WindowDoesNotValidException if the window is invalid.",
          py::call_guard<py::gil_scoped_release>())
      .def(
          "is_active",
          &Window::is_active,
          "Return whether this is the currently active window. Raises "
          "WindowDoesNotValidException if this window is invalid.",
          py::call_guard<py::gil_scoped_release>())
      .def(
          "get_size",
          [](const Window &self) {
            auto size = self.get_size();
            return size ? *size
                        : throw exceptions::WindowDoesNotValidException();
          },
          "Get current window size\n\n"
          "Returns:\n"
          "    Size: Current window dimensions\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "get_max_size",
          [](Window &self) {
            auto size = self.get_max_size();
            return size ? *size
                        : throw exceptions::WindowDoesNotValidException();
          },
          "Get max window size\n\n"
          "Returns:\n"
          "    Size: Max window dimensions\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "get_min_size",
          [](Window &self) {
            auto size = self.get_min_size();
            return size ? *size
                        : throw exceptions::WindowDoesNotValidException();
          },
          "Get min window size\n\n"
          "Returns:\n"
          "    Size: Min window dimensions\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def(
          "get_screenshot", [](Window &self) { return self.get_screenshot(); },
          "Get current window image\n\n"
          "Returns:\n"
          "    ndarray: image in ndarray\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotValidException: If window is "
          "invalid")
      .def("to_foreground", &Window::to_foreground,
           "Moved window to foreground\n\n"
           "Raises:\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window "
           "is invalid")
      .def("to_background", &Window::to_background,
           "Moved window to background\n\n"
           "Raises:\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window "
           "is invalid")
      .def("set_minimize", &Window::set_minimize,
           "Set window active state\n\n"
           "Args:\n"
           "    is_minimize (bool): True to activate window\n\n"
           "Raises:\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window "
           "is invalid",
           py::arg("is_minimize"))
      .def("set_active", &Window::set_active,
           "Request that this window become active, or transfer activation away from it. "
           "The request is best effort and may be denied by the operating system. "
           "Raises WindowDoesNotValidException if this window is invalid.",
           py::arg("is_active"), py::call_guard<py::gil_scoped_release>())
      .def("set_fullscreen", &Window::set_fullscreen,
           "Maximize or restore the window\n\n"
           "Args:\n"
           "    is_fullscreen (bool): True to window on fullscreen\n\n"
           "Raises:\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window "
           "is invalid",
           py::arg("is_maximize"))
      .def("resize", py::overload_cast<AbsoluteSize>(&Window::resize),
           "Resize the window\n\n"
           "Args:\n"
           "    size (appwindows.geometry.Size): New window dimensions\n\n"
           "Raises:\n"
           "    appwindows.exceptions.InvalidSizeException: If size is invalid\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window is invalid",
           py::arg("size"), py::call_guard<py::gil_scoped_release>())
      .def("resize", py::overload_cast<const RelativeSize&, bool>(&Window::resize),
           "Resize relative to the virtual desktop work area or full monitor bounds", py::arg("size"),
           py::arg("use_monitor") = false,
           py::call_guard<py::gil_scoped_release>())
      .def("move", py::overload_cast<AbsolutePoint>(&Window::move),
           "Move window to specified position\n\n"
           "Args:\n"
           "    point (appwindows.geometry.Point): New window position\n\n"
           "Raises:\n"
           "    appwindows.exceptions.WindowDoesNotValidException: If window "
           "is invalid",
           py::arg("point"), py::call_guard<py::gil_scoped_release>())
      .def("move", py::overload_cast<const RelativePoint&, bool>(&Window::move),
           "Move relative to the virtual desktop work area or full monitor bounds", py::arg("point"),
           py::arg("use_monitor") = false,
           py::call_guard<py::gil_scoped_release>())
      .def("close", &Window::close,
           "Request that the window close. The "
           "request may be ignored by the application.");
}

void bind_finder(py::module &m) {
  py::class_<Finder, std::shared_ptr<Finder>>(
      m, "Finder", "Interface for finding application windows")
      .def(
          "get_window_by_title",
          [](const Finder &self, const std::string &title) {
            return self.get_window_by_title(title);
          },
          "Find window by its title substring\n\n"
          "Args:\n"
          "    title (str): Window title to search for\n\n"
          "Returns:\n"
          "    Window: Found window\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotFoundxception: If window is "
          "not found",
          py::arg("title"), py::call_guard<py::gil_scoped_release>())
      .def(
          "get_window_by_process_id",
          [](const Finder &self, const int process_id) {
            return self.get_window_by_process_id(process_id);
          },
          "Find window by process id\n\n"
          "Args:\n"
          "    process_id (int): Window title to search for\n\n"
          "Returns:\n"
          "    Window | None: Found window or null if window does not exist\n\n"
          "Raises:\n"
          "    appwindows.exceptions.WindowDoesNotFoundxception: If window is "
          "not found",
          py::arg("process_id"))
      .def(
          "get_all_windows",
          [](const Finder &self) { return self.get_all_windows(); },
          "Find all opened windows\n\n"
          "Returns:\n"
          "    list[Window]: Found windows\n\n")
      .def("get_active_window", &Finder::get_active_window,
           "Get the currently active application window. Returns None if unavailable.",
           py::call_guard<py::gil_scoped_release>())
      .def("get_window_at", &Finder::get_window_at, py::arg("point"),
           "Find the top eligible visible window at a screen coordinate, or None.",
           py::call_guard<py::gil_scoped_release>())
      .def(
          "get_all_titles",
          [](const Finder &self) { return self.get_all_titles(); },
          "Get all window titles\n\n"
          "Returns:\n"
          "    list[str]: Found titles\n\n",
          py::call_guard<py::gil_scoped_release>())
      .def(
          "get_os", [](const Finder &self) { return *self.get_os(); },
          "Get os and graphical shell\n\n"
          "Returns:\n"
          "    str: your <<os>>::<<graphical shell>>\n\n");
}

}  // namespace appwindows::core
