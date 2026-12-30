from types import SimpleNamespace

import pytest

import appwindows.triggers as triggers
from appwindows import (
    Desktops,
    Finder,
    Window,
)
from appwindows.triggers import Handlers
from appwindows.triggers.events import (
    Event,
    EventClosed,
    EventFocusGained,
    EventFocusLost,
    EventMinimized,
    EventMoved,
    EventResized,
    EventRestored,
    EventTitleChanged,
)


class FakeHandlersNative:
    def __init__(self):
        self.event_type = None
        self.callback = None

    def _register_handler(self, event_type, callback):
        self.event_type = event_type
        self.callback = callback


@pytest.mark.parametrize(
    "event_type",
    [
        EventMoved,
        EventResized,
        EventClosed,
        EventTitleChanged,
        EventFocusGained,
        EventFocusLost,
        EventMinimized,
        EventRestored,
    ],
)
def test_handlers_register_accepts_supported_event_types(monkeypatch, event_type):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    def callback(window: Window) -> None:
        pass

    registered_callback = handlers.register(event_type)(callback)

    assert registered_callback is callback
    assert native_handlers.event_type is event_type
    assert callable(native_handlers.callback)


@pytest.mark.parametrize("event_type", [Event, object, "EventMoved"])
def test_handlers_register_rejects_unsupported_event_types(event_type):
    handlers = Handlers()

    with pytest.raises(TypeError, match="event_type must be"):
        handlers.register(event_type)


def test_handlers_register_rejects_untyped_parameters(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    with pytest.raises(TypeError, match="each handler parameter"):
        handlers.register(EventMoved)(lambda window: None)


def test_handlers_register_rejects_unsupported_annotation(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    def callback(value: int) -> None:
        pass

    with pytest.raises(TypeError, match="each handler parameter"):
        handlers.register(EventMoved)(callback)


def test_handlers_register_rejects_unresolved_annotation(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    def callback(window: "MissingDependency") -> None:
        pass

    with pytest.raises(TypeError, match="handler annotations could not be resolved"):
        handlers.register(EventMoved)(callback)


def test_handlers_injects_dependencies_by_annotation_and_parameter_kind(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()
    window = object()
    desktops = object()
    finder = object()
    received = []

    @handlers.register(EventMoved)
    def callback(
        current_window: Window,
        *,
        current_desktops: Desktops,
        current_finder: Finder,
    ) -> None:
        received.append((current_window, current_desktops, current_finder))

    context = SimpleNamespace(window=window, desktops=desktops, finder=finder)
    native_handlers.callback(context, EventMoved())

    assert received == [(window, desktops, finder)]


def test_handlers_rejects_variadic_parameters(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    with pytest.raises(TypeError, match="variadic handler parameters"):
        handlers.register(EventMoved)(lambda *args: None)


def test_handlers_raise_when_injected_dependency_is_unavailable(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()

    @handlers.register(EventMoved)
    def callback(window: Window) -> None:
        pass

    context = SimpleNamespace(window=None, desktops=object(), finder=object())
    with pytest.raises(RuntimeError, match="dependency is unavailable: window"):
        native_handlers.callback(context, EventMoved())
