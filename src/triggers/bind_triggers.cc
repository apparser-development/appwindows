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
#include "events/focus_gained.h"
#include "events/focus_lost.h"
#include "events/minimized.h"
#include "events/moved.h"
#include "events/resized.h"
#include "events/restored.h"
#include "events/title_changed.h"
#include "events/app_started.h"
#include "events/app_exited.h"
#include "events/app_window_appeared.h"
#include "events/app_window_disappeared.h"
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
  if (event_type.is(py::type::of<EventTitleChanged>())) {
    return std::type_index(typeid(EventTitleChanged));
  }
  if (event_type.is(py::type::of<EventFocusGained>())) {
    return std::type_index(typeid(EventFocusGained));
  }
  if (event_type.is(py::type::of<EventFocusLost>())) {
    return std::type_index(typeid(EventFocusLost));
  }
  if (event_type.is(py::type::of<EventMinimized>())) {
    return std::type_index(typeid(EventMinimized));
  }
  if (event_type.is(py::type::of<EventRestored>())) {
    return std::type_index(typeid(EventRestored));
  }
  if (event_type.is(py::type::of<EventAppStarted>())) return std::type_index(typeid(EventAppStarted));
  if (event_type.is(py::type::of<EventAppExited>())) return std::type_index(typeid(EventAppExited));
  if (event_type.is(py::type::of<EventAppWindowAppeared>())) return std::type_index(typeid(EventAppWindowAppeared));
  if (event_type.is(py::type::of<EventAppWindowDisappeared>())) return std::type_index(typeid(EventAppWindowDisappeared));
  throw py::type_error("event_type must be a supported event class");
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
  py::class_<EventTitleChanged, Event, std::shared_ptr<EventTitleChanged>>(
      events, "EventTitleChanged").def(py::init<>());
  py::class_<EventFocusGained, Event, std::shared_ptr<EventFocusGained>>(
      events, "EventFocusGained").def(py::init<>());
  py::class_<EventFocusLost, Event, std::shared_ptr<EventFocusLost>>(
      events, "EventFocusLost").def(py::init<>());
  py::class_<EventMinimized, Event, std::shared_ptr<EventMinimized>>(
      events, "EventMinimized").def(py::init<>());
  py::class_<EventRestored, Event, std::shared_ptr<EventRestored>>(
      events, "EventRestored").def(py::init<>());

  py::class_<EventAppStarted, Event, std::shared_ptr<EventAppStarted>>(events, "EventAppStarted").def(py::init<>());
  py::class_<EventAppExited, Event, std::shared_ptr<EventAppExited>>(events, "EventAppExited").def(py::init<>());
  py::class_<EventAppWindowAppeared, Event, std::shared_ptr<EventAppWindowAppeared>>(events, "EventAppWindowAppeared").def(py::init<>());
  py::class_<EventAppWindowDisappeared, Event, std::shared_ptr<EventAppWindowDisappeared>>(events, "EventAppWindowDisappeared").def(py::init<>());

  py::class_<Context>(module, "_EventContext")
      .def_readonly("window", &Context::window)
      .def_readonly("desktops", &Context::desktops)
      .def_readonly("finder", &Context::finder)
      .def_readonly("app", &Context::app);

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
          [](Process& self, py::object target) {
            if (py::isinstance<core::App>(target)) {
              auto app = target.cast<std::shared_ptr<core::App>>();
              if (!app) throw py::type_error("start expects a valid Window or App");
              Context context{nullptr, appwindows::get_desktops(), appwindows::get_finder(), std::move(app)};
              py::gil_scoped_release release;
              self.start_app(std::move(context));
            } else if (py::isinstance<core::Window>(target)) {
              auto window = target.cast<std::shared_ptr<core::Window>>();
              if (!window) throw py::type_error("start expects a valid Window or App");
              Context context{std::move(window), appwindows::get_desktops(), appwindows::get_finder()};
              py::gil_scoped_release release;
              self.start(std::move(context));
            } else throw py::type_error("start expects a Window or App");
          },
          py::arg("window"))
      .def(
          "start_hidden",
          [](Process& self, py::object target) {
            if (py::isinstance<core::App>(target)) {
              auto app = target.cast<std::shared_ptr<core::App>>();
              if (!app) throw py::type_error("start_hidden expects a valid Window or App");
              Context context{nullptr, appwindows::get_desktops(), appwindows::get_finder(), std::move(app)};
              py::gil_scoped_release release;
              self.start_app_hidden(std::move(context));
            } else if (py::isinstance<core::Window>(target)) {
              auto window = target.cast<std::shared_ptr<core::Window>>();
              if (!window) throw py::type_error("start_hidden expects a valid Window or App");
              Context context{std::move(window), appwindows::get_desktops(), appwindows::get_finder()};
              py::gil_scoped_release release;
              self.start_hidden(std::move(context));
            } else throw py::type_error("start_hidden expects a Window or App");
          },
          py::arg("window"))
      .def("stop", &Process::stop,
           py::call_guard<py::gil_scoped_release>());

  module.def("_get_process", &appwindows::get_process,
             "Create a platform-specific window event process");
}

}  // namespace appwindows::triggers
