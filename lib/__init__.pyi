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
    Interface for finding application windows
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
        """Find the top eligible visible window at a screen coordinate, or None."""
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
            process_id (int): Window title to search for
        
        Returns:
            Window | None: Found window or null if window does not exist
        
        Raises:
            appwindows.exceptions.WindowDoesNotFoundxception: If window is not found
        """
    def get_window_by_title(self, title: str) -> Window:
        """
        Find window by its title substring
        
        Args:
            title (str): Window title to search for
        
        Returns:
            Window: Found window
        
        Raises:
            appwindows.exceptions.WindowDoesNotFoundxception: If window is not found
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
    @typing.overload
    def move(self, point: geometry.Point) -> None:
        """
        Move window to specified position
        
        Args:
            point (appwindows.geometry.Point): New window position
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    @typing.overload
    def move(self, point: geometry.RelativePoint, use_monitor: bool = False) -> None:
        """Move relative to the desktop work area, or full monitor bounds when use_monitor is true."""

    @typing.overload
    def resize(self, size: geometry.Size) -> None:
        """
        Resize the window
        
        Args:
            size (appwindows.geometry.Size): New window dimensions
        
        Raises:
            appwindows.exceptions.InvalidSizeException: If size is invalid
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    @typing.overload
    def resize(self, size: geometry.RelativeSize, use_monitor: bool = False) -> None:
        """Resize relative to the desktop work area, or full monitor bounds when use_monitor is true."""

    def set_fullscreen(self, is_maximize: bool) -> None:
        """
        Maximize or restore the window
        
        Args:
            is_fullscreen (bool): True to window on fullscreen
        
        Raises:
            appwindows.exceptions.WindowDoesNotValidException: If window is invalid
        """
    def set_minimize(self, is_minimize: bool) -> None:
        """
        Set window active state
        
        Args:
            is_minimize (bool): True to activate window
        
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
    """Controller for an application process started from an executable path."""
    def __init__(self, path: str) -> None: ...
    def start(self) -> None:
        """Launch the application. Raises RuntimeError if it is already running."""
    def stop(self) -> None:
        """Request a graceful stop, then force-stop after a bounded wait if needed."""
    def get_windows(self) -> list[Window]:
        """Enumerate windows owned by the launched process and its current descendants."""

def get_finder() -> Finder:
    """
    Get the window finder instance
    
    Returns:
        Finder: Instance of window finder interface
    """

class Desktop:
    """Virtual desktop work area information."""
    @property
    def desktop_id(self) -> typing.Optional[str]: ...
    @property
    def work_origin(self) -> geometry.Point: ...
    @property
    def work_size(self) -> geometry.Size: ...

class Desktops:
    """Virtual desktop controls."""
    def get_desktop(self, window: Window) -> Desktop: ...
    def get_desktop_ids(self) -> list[str]: ...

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
    """Monitor controls."""
    def get_all_monitors(self) -> list[Monitor]: ...
    def get_monitor(self, window: Window) -> Monitor: ...

def get_monitors() -> Monitors:
    """Get monitor controls."""
