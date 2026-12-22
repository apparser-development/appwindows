#include "bind_geometry.h"

#include <pybind11/pybind11.h>

#include "absolute/point.h"
#include "quad_points.h"
#include "absolute/size.h"
#include "relative/point.h"
#include "relative/size.h"

namespace py = pybind11;

namespace appwindows::core::geometry {

void bind_geometry(py::module &m) {
  py::class_<appwindows::core::AbsolutePoint>(
      m, "Point", "Represents a 2D point with x and y coordinates")
      .def(py::init<int, int>(),
           "Create a point with specified coordinates\n\n"
           "Args:\n"
           "    x (int): X coordinate\n"
           "    y (int): Y coordinate",
           py::arg("x"), py::arg("y"))
      .def("__add__", &appwindows::core::AbsolutePoint::operator+, "Add two points")
      .def("__sub__", &appwindows::core::AbsolutePoint::operator-,
           "Subtract two points")
      .def("__mul__", &appwindows::core::AbsolutePoint::operator*,
           "Multiply two points")
      .def("__truediv__", &appwindows::core::AbsolutePoint::operator/,
           "Divide two points")
      .def("__eq__",
           [](const AbsolutePoint &self, const AbsolutePoint &other) {
             return self == other;
           },
           "Points is equal")
      .def(
          "__str__",
          [](const appwindows::core::AbsolutePoint &self) { return self.to_string(); },
          "To string")
      .def_property_readonly("x", &appwindows::core::AbsolutePoint::get_x,
                             "X coordinate")
      .def_property_readonly("y", &appwindows::core::AbsolutePoint::get_y,
                             "Y coordinate");

  py::class_<appwindows::core::AbsoluteSize>(
      m, "Size", "Represents dimensions with width and height")
      .def(py::init<int, int>(),
           "Create size with specified dimensions\n\n"
           "Args:\n"
           "    width (int): Width dimension\n"
           "    height (int): Height dimension\n\n"
           "Raises:\n"
           "    InvalidSizeException: If width or height are invalid",
           py::arg("width"), py::arg("height"))
      .def(
          "__str__",
          [](const appwindows::core::AbsoluteSize &self) { return self.to_string(); },
          "To string")
      .def("__eq__",
           [](const AbsoluteSize &self, const AbsoluteSize &other) {
             return self == other;
           },
           "Sizes are equal")
      .def_property_readonly("width", &appwindows::core::AbsoluteSize::get_width,
                             "Width dimension")
      .def_property_readonly("height", &appwindows::core::AbsoluteSize::get_height,
                             "Height dimension");

  py::class_<appwindows::core::RelativePoint>(m, "RelativePoint",
                                               "A point in relative coordinates")
      .def(py::init<double, double>(),
           "Create a relative point with finite coordinates.",
           py::arg("x"), py::arg("y"))
      .def("__str__", [](const appwindows::core::RelativePoint &self) {
        return self.to_string();
      })
      .def("__eq__", [](const appwindows::core::RelativePoint &self,
                        const appwindows::core::RelativePoint &other) {
        return self == other;
      })
      .def_property_readonly("x", &appwindows::core::RelativePoint::get_x)
      .def_property_readonly("y", &appwindows::core::RelativePoint::get_y)
      .def("to_absolute", &appwindows::core::RelativePoint::to_absolute,
           "Scale by reference_size, round to pixels, and add origin.",
           py::arg("reference_size"),
           py::arg("origin") = appwindows::core::AbsolutePoint(0, 0));

  py::class_<appwindows::core::RelativeSize>(m, "RelativeSize",
                                              "A size in relative coordinates")
      .def(py::init<double, double>(),
           "Create a relative size with finite dimensions.",
           py::arg("width"), py::arg("height"))
      .def("__str__", [](const appwindows::core::RelativeSize &self) {
        return self.to_string();
      })
      .def("__eq__", [](const appwindows::core::RelativeSize &self,
                        const appwindows::core::RelativeSize &other) {
        return self == other;
      })
      .def_property_readonly("width", &appwindows::core::RelativeSize::get_width)
      .def_property_readonly("height", &appwindows::core::RelativeSize::get_height)
      .def("to_absolute", &appwindows::core::RelativeSize::to_absolute,
           "Scale by reference_size and round to pixels. A non-positive resulting "
           "dimension raises InvalidSizeException.",
           py::arg("reference_size"));

  py::class_<appwindows::core::QuadPoints>(m, "QuadPoints",
                                           "Vertices of a quadrilateral")
      .def(py::init<AbsolutePoint, AbsolutePoint, AbsolutePoint, AbsolutePoint>(),
           "QuadPoints constructor\n\n"
           "Args:\n"
           "    left_top (appwindows.geometry.Point): left top point\n"
           "    right_top (appwindows.geometry.Point): right top point\n"
           "    right_bottom (appwindows.geometry.Point): right bottom point\n"
           "    left_bottom (appwindows.geometry.Point): left bottom point",
           py::arg("left_top"), py::arg("right_top"), py::arg("right_bottom"),
           py::arg("left_bottom"))
      .def(
          "__str__",
          [](const appwindows::core::QuadPoints &self) { return self.to_string(); },
          "To string")
      .def_property_readonly("left_top",
                             &appwindows::core::QuadPoints::get_left_top,
                             "Left top point")
      .def_property_readonly("right_top",
                             &appwindows::core::QuadPoints::get_right_top,
                             "Right top point")
      .def_property_readonly("right_bottom",
                             &appwindows::core::QuadPoints::get_right_bottom,
                             "Right bottom point")
      .def_property_readonly("left_bottom",
                             &appwindows::core::QuadPoints::get_left_bottom,
                             "Left bottom point");
}

}  // namespace appwindows::core::geometry
