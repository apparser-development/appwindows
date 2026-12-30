from __future__ import annotations

class Event:
    def __str__(self) -> str: ...

class EventMoved(Event):
    def __init__(self) -> None: ...

class EventResized(Event):
    def __init__(self) -> None: ...

class EventClosed(Event):
    def __init__(self) -> None: ...

class EventTitleChanged(Event):
    def __init__(self) -> None: ...

class EventFocusGained(Event):
    def __init__(self) -> None: ...

class EventFocusLost(Event):
    def __init__(self) -> None: ...

class EventMinimized(Event):
    def __init__(self) -> None: ...

class EventRestored(Event):
    def __init__(self) -> None: ...

__all__: list[str]
