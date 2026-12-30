from __future__ import annotations

class Event:
    """Base class for window event marker objects."""
    def __str__(self) -> str: ...

class EventMoved(Event):
    """Marker for a window move event."""
    def __init__(self) -> None: ...

class EventResized(Event):
    """Marker for a window resize event."""
    def __init__(self) -> None: ...

class EventClosed(Event):
    """Marker for a window close event."""
    def __init__(self) -> None: ...

class EventTitleChanged(Event):
    """Marker for a window title change event."""
    def __init__(self) -> None: ...

class EventFocusGained(Event):
    """Marker for a window focus gained event."""
    def __init__(self) -> None: ...

class EventFocusLost(Event):
    """Marker for a window focus lost event."""
    def __init__(self) -> None: ...

class EventMinimized(Event):
    """Marker for a window minimized event."""
    def __init__(self) -> None: ...

class EventRestored(Event):
    """Marker for a window restored event."""
    def __init__(self) -> None: ...

class EventAppStarted(Event):
    """Marker emitted when a monitored app starts after monitoring begins."""
    def __init__(self) -> None: ...

class EventAppExited(Event):
    """Marker emitted when the monitored launch's main process exits."""
    def __init__(self) -> None: ...

class EventAppWindowAppeared(Event):
    """Marker emitted when a window belonging to a monitored app appears."""
    def __init__(self) -> None: ...

class EventAppWindowDisappeared(Event):
    """Marker for a still valid window that leaves the observed app window set."""
    def __init__(self) -> None: ...

__all__: list[str]
