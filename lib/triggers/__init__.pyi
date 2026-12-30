from __future__ import annotations

from typing import Callable, Type, TypeVar, Union

from ..appwindows import App, Desktops, Finder, Window
from .events import Event as _Event

_E = TypeVar("_E", bound=_Event)

class Handlers:
    """Store callbacks registered for concrete window or app event classes."""
    def __init__(self) -> None:
        """Create an empty handler registry."""
    def register(self, event_type: Type[_E]) -> Callable[[Callable[..., None]], Callable[..., None]]:
        """Register a callback for an event class.

        Callback parameters are injected by type annotation. App lifecycle
        handlers may request ``App``, ``Desktops``, or ``Finder``. Window
        handlers may request ``App``, ``Window``, ``Desktops``, or ``Finder``;
        a dependency must be available in the selected start mode.
        """

class Process:
    """Platform event observer for one window or app."""
    def add_handlers(self, handlers: Handlers) -> None:
        """Attach a handler registry to this observer."""
    def start(self, window: Union[Window, App]) -> None:
        """Block while observing a window or app until it closes/exits or stop is called.

        App events are emitted only when started with an App. The app launch
        state at startup is the baseline, so an already-running app does not
        emit a synthetic started event.
        """
    def start_hidden(self, window: Union[Window, App]) -> None:
        """Observe a window or app in a background thread.

        App events are emitted only in App mode, using the initial launch state
        as the baseline.
        """
    def stop(self) -> None:
        """Stop observing events."""

def get_process() -> Process:
    """Create the event observer for the current platform."""

__all__: list[str]
