#include "bind_triggers.h"

#include <memory>
#include <stdexcept>
#include <typeindex>
#include <utility>

#include <pybind11/functional.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "../core/platform.h"
#include "context.h"
#include "events/closed.h"
#include "events/event.h"
#include "events/moved.h"
#include "events/resized.h"
#include "handlers.h"
#include "base_process.h"

namespace py = pybind11;

namespace appwindows::triggers {
namespace {

std::type_index event_type_from_python(const py::handle& event_type) {
  if (event_type.is(py::type::of<EventMoved>())) {
    return std::type_index(typeid(EventMoved));
  }
  if (event_type.is(py::type::of<EventResized>())) {
    return std::type_index(typeid(EventResized));
  }
  if (event_type.is(py::type::of<EventClosed>())) {
    return std::type_index(typeid(EventClosed));
  }
  throw py::type_error("event_type must be EventMoved, EventResized, or EventClosed");
}

}  // namespace

void bind_triggers(py::module_& module) {
  auto events = module.def_submodule("events", "window event types");
  py::class_<Event, std::shared_ptr<Event>>(events, "Event")
      .def("__str__", &Event::to_string);
  py::class_<EventMoved, Event, std::shared_ptr<EventMoved>>(events,
                                                             "EventMoved")
      .def(py::init<>());
  py::class_<EventResized, Event, std::shared_ptr<EventResized>>(events,
                                                                 "EventResized")
      .def(py::init<>());
  py::class_<EventClosed, Event, std::shared_ptr<EventClosed>>(events,
                                                               "EventClosed")
      .def(py::init<>());

  py::class_<Context>(module, "_EventContext")
      .def_readonly("window", &Context::window)
      .def_readonly("desktops", &Context::desktops)
      .def_readonly("finder", &Context::finder);

  py::class_<Handlers, std::shared_ptr<Handlers>>(module, "_Handlers")
      .def(py::init<>())
      .def("_register_handler",
           [](Handlers& self, const py::object& event_type,
              py::function callback) {
             const auto type = event_type_from_python(event_type);
             auto callback_owner =
                 std::make_shared<py::function>(std::move(callback));
             self.register_handler(
                 type, [callback_owner](const Context& context,
                                        const Event& event) {
                   py::gil_scoped_acquire acquire;
                   auto python_context = py::cast(context);
                   auto python_event =
                       py::cast(&event, py::return_value_policy::reference);
                   (*callback_owner)(std::move(python_context),
                                     std::move(python_event));
                 });
           },
           py::arg("event_type"), py::arg("callback"));

  py::class_<Process, std::shared_ptr<Process>>(module, "_Process")
      .def("add_handlers", &Process::add_handlers, py::arg("handlers"))
      .def(
          "start",
          [](Process& self, std::shared_ptr<core::Window> window) {
            if (!window) {
              throw py::value_error("window must not be None");
            }
            self.start(Context{std::move(window), appwindows::get_desktops(),
                               appwindows::get_finder()});
          },
          py::arg("window"), py::call_guard<py::gil_scoped_release>())
      .def(
          "start_hidden",
          [](Process& self, std::shared_ptr<core::Window> window) {
            if (!window) {
              throw py::value_error("window must not be None");
            }
            self.start_hidden(Context{std::move(window), appwindows::get_desktops(),
                                      appwindows::get_finder()});
          },
          py::arg("window"), py::call_guard<py::gil_scoped_release>())
      .def("stop", &Process::stop,
           py::call_guard<py::gil_scoped_release>());

  module.def("_get_process", &appwindows::get_process,
             "Create a platform-specific window event process");
}

}  // namespace appwindows::triggers
