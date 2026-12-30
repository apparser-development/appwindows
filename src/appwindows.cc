#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "./core/bind.h"
#include "./core/exceptions/bind_exceptions.h"
#include "./core/geometry/bind_geometry.h"
#include "./core/platform.h"
#include "./triggers/bind_triggers.h"

namespace py = pybind11;

PYBIND11_MODULE(appwindows, m) {
  m.doc() =
      "Python bindings for appwindows library\n\n"
      "The appwindows library solves the problem of working with a graphical "
      "shell on different operating systems.";

  auto geometry = m.def_submodule("geometry", "classes for work with geometry");
  auto exceptions = m.def_submodule("exceptions", "exception classes");
  auto triggers = m.def_submodule("triggers", "window event handlers");

  appwindows::core::geometry::bind_geometry(geometry);
  appwindows::core::exceptions::bind_exceptions(exceptions);

  appwindows::core::bind_window(m);
  appwindows::core::bind_app(m);
  appwindows::core::bind_finder(m);
  appwindows::core::bind_desktops(m);
  appwindows::core::bind_monitors(m);
  appwindows::triggers::bind_triggers(triggers);

  m.def("get_finder", &appwindows::get_finder,
        "Get the window finder instance\n\n"
        "Returns:\n"
        "    Finder: Instance of window finder interface");
  m.def("get_desktops", &appwindows::get_desktops, "Get virtual desktop controls.");
  m.def("get_monitors", &appwindows::get_monitors, "Get monitor controls.");
}
