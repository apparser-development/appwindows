#pragma once

#include <pybind11/pybind11.h>

namespace appwindows::triggers {

void bind_triggers(pybind11::module_& module);

}  // namespace appwindows::triggers
