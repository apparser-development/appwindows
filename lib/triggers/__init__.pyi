from __future__ import annotations

from typing import Callable, Type, TypeVar

from ..appwindows import Desktops, Finder, Window
from .events import Event as _Event

_E = TypeVar("_E", bound=_Event)

class Handlers:
    """Store callbacks registered for concrete window event classes."""
    def __init__(self) -> None:
        """Create an empty handler registry."""
    def register(self, event_type: Type[_E]) -> Callable[[Callable[..., None]], Callable[..., None]]:
        """Register a callback for an event class.

        Callback parameters are injected by type annotation and must be
        ``Window``, ``Desktops``, or ``Finder``. The callback runs when the
        registered event occurs.
        """

class Process:
    """Platform event observer for one window."""
    def add_handlers(self, handlers: Handlers) -> None:
        """Attach a handler registry to this observer."""
    def start(self, window: Window) -> None:
        """Block while observing events for the window until it closes or stop is called."""
    def start_hidden(self, window: Window) -> None:
        """Observe events for the window in a background thread."""
    def stop(self) -> None:
        """Stop observing events."""

def get_process() -> Process:
    """Create the event observer for the current platform."""

__all__: list[str]
