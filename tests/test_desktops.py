import os
import sys
import time

import pytest

from appwindows import Desktop, Desktops, get_desktops, get_finder
from appwindows.geometry import Point, RelativePoint, RelativeSize, Size
from window_creators import get_creator


@pytest.fixture
def test_window():
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        pytest.skip("macOS window permissions are unavailable in GitHub Actions")
    creator = get_creator()
    try:
        creator.create_window("Test Window for Desktops", width=400, height=300)
        time.sleep(1)
        window = get_finder().get_window_by_title("Test Window for Desktops")
        assert window is not None
        yield window
    finally:
        creator.cleanup()


def test_get_desktops_returns_virtual_desktop_controls():
    controls = get_desktops()

    assert isinstance(controls, Desktops)
    assert callable(controls.get_desktop)
    assert callable(controls.get_desktop_ids)
    assert callable(controls.move_window_to_desktop)


def test_get_desktop_returns_work_area_for_window(test_window):
    desktop = get_desktops().get_desktop(test_window)

    assert isinstance(desktop, Desktop)
    assert desktop.work_origin is not None
    assert isinstance(desktop.work_origin, Point)
    assert isinstance(desktop.work_size, Size)
    assert desktop.work_size.width > 0
    assert desktop.work_size.height > 0
    assert desktop.desktop_id is None or isinstance(desktop.desktop_id, str)


def test_virtual_desktop_listing_respects_platform_support():
    desktops = get_desktops()
    if sys.platform == "darwin":
        with pytest.raises(NotImplementedError):
            desktops.get_desktop_ids()
        return

    try:
        desktop_ids = desktops.get_desktop_ids()
    except NotImplementedError:
        if sys.platform == "linux":
            pytest.skip("X11 window manager does not expose virtual desktops")
        raise

    assert isinstance(desktop_ids, list)
    assert desktop_ids
    assert all(isinstance(desktop_id, str) for desktop_id in desktop_ids)


def test_move_window_to_current_desktop_only(test_window):
    desktops = get_desktops()
    if sys.platform == "darwin":
        with pytest.raises(NotImplementedError):
            desktops.move_window_to_desktop(test_window, "current")
        return

    current_desktop = desktops.get_desktop(test_window)
    if current_desktop.desktop_id is None:
        pytest.skip("The window manager did not report the window desktop")
    try:
        desktop_ids = desktops.get_desktop_ids()
    except NotImplementedError:
        if sys.platform == "linux":
            pytest.skip("X11 window manager does not support desktop moves")
        raise
    if current_desktop.desktop_id not in desktop_ids:
        pytest.skip("The window's current desktop is absent from the reported list")

    # This leaves the test window on the desktop it already occupies.
    desktops.move_window_to_desktop(test_window, current_desktop.desktop_id)


def test_relative_move_and_resize_use_window_work_area(test_window):
    desktops = get_desktops()
    desktop = desktops.get_desktop(test_window)
    old_points = test_window.get_points()
    old_size = test_window.get_size()
    relative_point = RelativePoint(0.25, 0.25)
    relative_size = RelativeSize(0.5, 0.5)
    target_point = Point(
        desktop.work_origin.x + int(desktop.work_size.width * 0.25 + 0.5),
        desktop.work_origin.y + int(desktop.work_size.height * 0.25 + 0.5),
    )
    target_size = Size(
        int(desktop.work_size.width * 0.5 + 0.5),
        int(desktop.work_size.height * 0.5 + 0.5),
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
