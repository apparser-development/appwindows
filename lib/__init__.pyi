"""
Python bindings for appwindows library

The appwindows library solves the problem of working with a graphical shell on different operating systems.
"""
from __future__ import annotations
import numpy
import numpy.typing
import typing
from . import exceptions
from . import geometry
__all__: list[str] = ['Finder', 'Window', 'Desktops', 'Desktop', 'Monitors', 'Monitor', 'App', 'exceptions', 'geometry', 'get_finder', 'get_desktops', 'get_monitors']
class Finder:
    """
    Interface for finding application windows.

    Window enumeration and hit-testing return platform-eligible windows; the
    active window is None when the platform cannot identify one.
    """
    def get_all_titles(self) -> list[str]:
        """
        Get all window titles
        
        Returns:
            list[str]: Found titles
        """
    def get_all_windows(self) -> list[Window]:
        """
        Find all opened windows
        
        Returns:
            list[Window]: Found windows
        """
    def get_active_window(self) -> typing.Optional[Window]:
        """Get the currently active application window, or None if unavailable."""
    def get_window_at(self, point: geometry.Point) -> typing.Optional[Window]:
        """Find the top eligible visible window containing a screen point.

        Args:
            point: Absolute screen coordinates.

        Returns:
            The frontmost eligible visible window at the point, or None when
            no eligible window contains it.
        """
    def get_os(self) -> str:
        """
        Get os and graphical shell
        
        Returns:
            str: your <<os>>::<<graphical shell>>
        """
    def get_window_by_process_id(self, process_id: typing.SupportsInt) -> Window:
        """
        Find window by process id
        
        Args:
            process_id (int): Process ID to search for
        
        Returns:
            Window: The matching window.
        
        Raises:
            appwindows.exceptions.WindowDoesNotFoundException: If window is not found
        """
    def get_window_by_title(self, title: str) -> Window:
        """
        Find window by its title substring
        
        Args:
            title (str): Window title to search for
        
        Returns:
            Window: Found window
        
        Raises:
            appwindows.exceptions.WindowDoesNotFoundException: If window is not found
        """
class Window:
    """
    Interface representing an application window
    """
    def close(self) -> None:
        """
        Request that the window close. The application
        may ignore the request.
        """
    def get_points(self) -> geometry.QuadPoints:
        """
        Get all points associated with the window
        
        Returns:
            appwindows.geometry.QuadPoints: QuadPoints object with all points
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_process_id(self) -> int:
        """
        Get the window process id
        
        Returns:
            int: process id
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_screenshot(self) -> numpy.typing.NDArray[numpy.uint8]:
        """
        Get current window image
        
        Returns:
            ndarray: image in ndarray
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_size(self) -> geometry.Size:
        """
        Get current window size
        
        Returns:
            Size: Current window dimensions
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_min_size(self) -> geometry.Size:
        """
        Get min window size
        
        Returns:
            Size: Min window dimensions
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_max_size(self) -> geometry.Size:
        """
        Get max window size
        
        Returns:
            Size: Max window dimensions
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def get_title(self) -> str:
        """
        Get the window title
        
        Returns:
            str: Window title
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def is_valid(self) -> bool:
        """
        Is window valid
        
        Returns:
            bool: is valid
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def is_minimized(self) -> typing.Optional[bool]:
        """Return minimized state, or None when the platform cannot determine it.

        Raises WindowDoesNotValidException if the window is invalid.
        """
    def is_active(self) -> bool:
        """Return whether this window is currently active.

        Raises WindowDoesNotValidException if the window is invalid.
        """
    def set_active(self, is_active: bool) -> None:
        """Request activation or transfer activation away from this window.

        When ``is_active`` is False, the request transfers focus to an
        available alternative window or application without minimizing or
        hiding this window. It does nothing if the window is already in the
        requested state. The operating system may deny the request.

        Args:
            is_active: True to request activation; False to transfer activation
                away from this window.

        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If the window is invalid.
        """
    @typing.overload
    def move(self, point: geometry.RelativePoint, use_monitor: bool = False) -> None:
        """Move to a position expressed as a fraction of an available area.

        Args:
            point: Relative x and y coordinates. By default they are scaled
                against the virtual desktop work area. Set ``use_monitor`` to
                scale against the full bounds of the monitor containing the
                window.
            use_monitor: Use full monitor bounds instead of the desktop work
                area. Defaults to False.

        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If the window is invalid.
        """

    @typing.overload
    def move(self, point: geometry.Point) -> None:
        """
        Move window to an absolute screen position.

        Use the ``RelativePoint`` overload to position the window as a
        fraction of the desktop work area or its monitor bounds.
        
        Args:
            point (appwindows.geometry.Point): New window position
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    @typing.overload
    def resize(self, size: geometry.RelativeSize, use_monitor: bool = False) -> None:
        """Resize to dimensions expressed as fractions of an available area.

        Args:
            size: Relative width and height. By default they are scaled
                against the virtual desktop work area. Set ``use_monitor`` to
                scale against the full bounds of the monitor containing the
                window.
            use_monitor: Use full monitor bounds instead of the desktop work
                area. Defaults to False.

        Raises:
            appwindows.exceptions.InvalidSizeException: If the resulting size is invalid.
            appwindows.exceptions.WindowDoesNotValidException: If the window is invalid.
        """

    @typing.overload
    def resize(self, size: geometry.Size) -> None:
        """
        Resize the window to absolute pixel dimensions.

        Use the ``RelativeSize`` overload to size it as a fraction of the
        desktop work area or its monitor bounds.
        
        Args:
            size (appwindows.geometry.Size): New window dimensions
        
        Raises:
            appwindows.exceptions.InvalidSizeException: If size is invalid
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def set_fullscreen(self, is_maximize: bool) -> None:
        """
        Maximize or restore the window
        
        Args:
            is_maximize (bool): True to maximize the window
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def set_minimize(self, is_minimize: bool) -> None:
        """
        Minimize or restore the window.
        
        Args:
            is_minimize (bool): True to minimize the window
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def to_background(self) -> None:
        """
        Moved window to background
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def to_foreground(self) -> None:
        """
        Moved window to foreground
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
class App:
    """Control a launched process or attach to one using its window or PID.

    Attached controllers cannot start the process. ``stop()`` stops the root
    process, and ``get_windows()`` includes its current descendants.
    """
    @typing.overload
    def __init__(self, path: str) -> None: ...
    @typing.overload
    def __init__(self, window: Window) -> None: ...
    @typing.overload
    def __init__(self, pid: int) -> None: ...
    def start(self) -> None:
        """Launch the application. Attached controllers raise RuntimeError."""
    def stop(self) -> None:
        """Stop the controlled root process. Stopping the current process raises RuntimeError."""
    def get_windows(self) -> list[Window]:
        """Enumerate windows owned by the controlled process and its current descendants."""

def get_finder() -> Finder:
    """
    Get the window finder instance
    
    Returns:
        Finder: Instance of window finder interface
    """

class Desktop:
    """Virtual desktop work area information.

    ``desktop_id`` may be None on platforms without a desktop identifier.
    On macOS this describes the current Space.
    """
    @property
    def desktop_id(self) -> typing.Optional[str]: ...
    @property
    def work_origin(self) -> geometry.Point: ...
    @property
    def work_size(self) -> geometry.Size: ...

class Desktops:
    """Virtual desktop queries."""
    def get_desktop(self, window: Window) -> Desktop:
        """Get the virtual desktop containing a window (current Space on macOS)."""
    def get_desktop_ids(self) -> list[str]:
        """Get virtual desktop IDs; raises NotImplementedError on macOS."""

def get_desktops() -> Desktops:
    """Get virtual desktop controls."""

class Monitor:
    """Monitor geometry and work area."""
    @property
    def origin(self) -> geometry.Point: ...
    @property
    def size(self) -> geometry.Size: ...
    @property
    def work_origin(self) -> geometry.Point: ...
    @property
    def work_size(self) -> geometry.Size: ...

class Monitors:
    """Monitor geometry queries."""
    def get_all_monitors(self) -> list[Monitor]:
        """Get monitor geometries in stable platform enumeration order."""
    def get_monitor(self, window: Window) -> Monitor:
        """Get the monitor with the largest window intersection.

        Ties and windows outside all monitors use the monitor ordered first by
        y, x, width, then height.
        """

def get_monitors() -> Monitors:
    """Get monitor controls."""
