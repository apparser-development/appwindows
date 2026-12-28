from __future__ import annotations

from typing import Callable, Type, TypeVar

from .appwindows import Desktops, Finder, Window
from .appwindows.triggers import Event, EventClosed, EventMoved, EventResized

_E = TypeVar("_E", bound=Event)

class Handlers:
    def __init__(self) -> None: ...
    def register(self, event_type: Type[_E]) -> Callable[[Callable[..., None]], Callable[..., None]]: ...

class Process:
    def add_handlers(self, handlers: Handlers) -> None: ...
    def start(self, window: Window) -> None: ...
    def stop(self) -> None: ...

def get_process() -> Process: ...

__all__: list[str]
