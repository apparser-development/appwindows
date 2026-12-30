"""Python API for registering and running window event handlers."""

from __future__ import annotations

import inspect
from typing import Any, Callable, Dict, List, Union, get_type_hints

from ..appwindows import App, Desktops, Finder, Window
from ..appwindows.triggers import (
    _Handlers,
    _get_process,
)
from .events import EventClosed as _EventClosed
from .events import EventFocusGained as _EventFocusGained
from .events import EventFocusLost as _EventFocusLost
from .events import EventMinimized as _EventMinimized
from .events import EventMoved as _EventMoved
from .events import EventResized as _EventResized
from .events import EventRestored as _EventRestored
from .events import EventTitleChanged as _EventTitleChanged
from .events import EventAppExited as _EventAppExited
from .events import EventAppStarted as _EventAppStarted
from .events import EventAppWindowAppeared as _EventAppWindowAppeared
from .events import EventAppWindowDisappeared as _EventAppWindowDisappeared

_EVENT_TYPES = (
    _EventMoved,
    _EventResized,
    _EventClosed,
    _EventTitleChanged,
    _EventFocusGained,
    _EventFocusLost,
    _EventMinimized,
    _EventRestored,
    _EventAppStarted,
    _EventAppExited,
    _EventAppWindowAppeared,
    _EventAppWindowDisappeared,
)
_APP_EVENT_TYPES = (
    _EventAppStarted,
    _EventAppExited,
)
_DEPENDENCIES = {
    App: "app",
    Window: "window",
    Desktops: "desktops",
    Finder: "finder",
}


class Handlers:
    """Stores callbacks registered for concrete event marker classes."""

    def __init__(self) -> None:
        self._native = _Handlers()

    def register(self, event_type: type):
        """Register a callback for an event class and inject typed dependencies."""
        if event_type not in _EVENT_TYPES:
            raise TypeError("event_type must be a supported window event class")

        def decorator(callback: Callable[..., Any]) -> Callable[..., Any]:
            signature = inspect.signature(callback)
            try:
                annotations = get_type_hints(callback)
            except (NameError, TypeError) as error:
                raise TypeError("handler annotations could not be resolved") from error

            parameters = list(signature.parameters.values())
            dependencies: List[tuple[inspect.Parameter, str]] = []
            for parameter in parameters:
                if parameter.kind not in (
                    inspect.Parameter.POSITIONAL_ONLY,
                    inspect.Parameter.POSITIONAL_OR_KEYWORD,
                    inspect.Parameter.KEYWORD_ONLY,
                ):
                    raise TypeError("variadic handler parameters are not supported")

                annotation = annotations.get(parameter.name, parameter.annotation)
                if event_type in _APP_EVENT_TYPES:
                    allowed_dependencies = (App, Desktops, Finder)
                else:
                    allowed_dependencies = (App, Window, Desktops, Finder)
                if annotation not in allowed_dependencies:
                    raise TypeError(
                        "each handler parameter must be annotated as App, Desktops, "
                        "Finder, or Window where available for the event"
                    )
                dependencies.append((parameter, _DEPENDENCIES[annotation]))

            def dispatch(context: Any, _event: Any) -> None:
                args = []
                kwargs: Dict[str, Any] = {}
                for parameter, name in dependencies:
                    value = getattr(context, name)
                    if value is None:
                        raise RuntimeError("handler dependency is unavailable: " + name)
                    if parameter.kind == inspect.Parameter.KEYWORD_ONLY:
                        kwargs[parameter.name] = value
                    else:
                        args.append(value)
                callback(*args, **kwargs)

            self._native._register_handler(event_type, dispatch)
            return callback

        return decorator


class Process:
    """Platform event observer returned by :func:`get_process`."""

    def __init__(self, native_process: Any) -> None:
        self._native = native_process

    def add_handlers(self, handlers: Handlers) -> None:
        if not isinstance(handlers, Handlers):
            raise TypeError("handlers must be an appwindows.triggers.Handlers")
        self._native.add_handlers(handlers._native)

    def start(self, window: Union[Window, App]) -> None:
        """Block while observing a window or app until it closes/exits or stop() is called.

        App events are emitted only when started with an App. The app launch state
        at startup is the baseline, so an already-running app does not emit a
        synthetic started event.
        """
        self._native.start(window)

    def start_hidden(self, window: Union[Window, App]) -> None:
        """Start observing a window or app in a background thread.

        App events are emitted only in App mode; the app's initial launch state
        is used as the baseline.
        """
        self._native.start_hidden(window)

    def stop(self) -> None:
        self._native.stop()


def get_process() -> Process:
    """Create the event observer for the current platform."""
    return Process(_get_process())


__all__ = [
    "Handlers",
    "Process",
    "get_process",
]
