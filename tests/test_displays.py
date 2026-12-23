import os
import sys
import time

import pytest

from appwindows import Display, Displays, get_displays, get_finder
from appwindows.geometry import Point, RelativePoint, RelativeSize, Size
from window_creators import get_creator


@pytest.fixture
def test_window():
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        pytest.skip("macOS window permissions are unavailable in GitHub Actions")
    creator = get_creator()
    try:
        creator.create_window("Test Window for Displays", width=400, height=300)
        time.sleep(1)
        window = get_finder().get_window_by_title("Test Window for Displays")
        assert window is not None
        yield window
    finally:
        creator.cleanup()


def test_get_displays_returns_virtual_desktop_controls():
    controls = get_displays()

    assert isinstance(controls, Displays)
    assert callable(controls.get_display)
    assert callable(controls.get_desktop_ids)
    assert callable(controls.move_window_to_desktop)


def test_get_display_returns_work_area_for_window(test_window):
    display = get_displays().get_display(test_window)

    assert isinstance(display, Display)
    assert display.work_origin is not None
    assert isinstance(display.work_origin, Point)
    assert isinstance(display.work_size, Size)
    assert display.work_size.width > 0
    assert display.work_size.height > 0
    assert display.desktop_id is None or isinstance(display.desktop_id, str)


def test_virtual_desktop_listing_respects_platform_support():
    displays = get_displays()
    if sys.platform == "darwin":
        with pytest.raises(NotImplementedError):
            displays.get_desktop_ids()
        return

    try:
        desktop_ids = displays.get_desktop_ids()
    except NotImplementedError:
        if sys.platform == "linux":
            pytest.skip("X11 window manager does not expose virtual desktops")
        raise

    assert isinstance(desktop_ids, list)
    assert desktop_ids
    assert all(isinstance(desktop_id, str) for desktop_id in desktop_ids)


def test_move_window_to_current_desktop_only(test_window):
    displays = get_displays()
    if sys.platform == "darwin":
        with pytest.raises(NotImplementedError):
            displays.move_window_to_desktop(test_window, "current")
        return

    current_display = displays.get_display(test_window)
    if current_display.desktop_id is None:
        pytest.skip("The window manager did not report the window desktop")
    try:
        desktop_ids = displays.get_desktop_ids()
    except NotImplementedError:
        if sys.platform == "linux":
            pytest.skip("X11 window manager does not support desktop moves")
        raise
    if current_display.desktop_id not in desktop_ids:
        pytest.skip("The window's current desktop is absent from the reported list")

    # This leaves the test window on the desktop it already occupies.
    displays.move_window_to_desktop(test_window, current_display.desktop_id)


def test_relative_move_and_resize_use_window_work_area(test_window):
    displays = get_displays()
    display = displays.get_display(test_window)
    old_points = test_window.get_points()
    old_size = test_window.get_size()
    relative_point = RelativePoint(0.25, 0.25)
    relative_size = RelativeSize(0.5, 0.5)
    target_point = Point(
        display.work_origin.x + int(display.work_size.width * 0.25 + 0.5),
        display.work_origin.y + int(display.work_size.height * 0.25 + 0.5),
    )
    target_size = Size(
        int(display.work_size.width * 0.5 + 0.5),
        int(display.work_size.height * 0.5 + 0.5),
    )

    try:
        test_window.move(relative_point)
        test_window.resize(relative_size)
        time.sleep(0.5)

        new_points = test_window.get_points()
        new_size = test_window.get_size()
        assert new_points.left_top == target_point
        assert new_size == target_size
    finally:
        test_window.move(old_points.left_top)
        test_window.resize(old_size)
