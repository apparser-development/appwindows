#pragma once

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace appwindows::core {

void bind_window(py::module &m);
void bind_finder(py::module &m);
void bind_desktops(py::module &m);
void bind_monitors(py::module &m);
void bind_app(py::module &m);

}  // namespace appwindows::core
