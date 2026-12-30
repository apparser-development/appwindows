import os
import sys
import time

import pytest

from appwindows import Monitor, Monitors, get_desktops, get_finder, get_monitors
from appwindows.geometry import Point, RelativePoint, RelativeSize, Size
from window_creators import get_creator


@pytest.fixture
def test_window():
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        pytest.skip("macOS window permissions are unavailable in GitHub Actions")
    creator = get_creator()
    try:
        creator.create_window("Test Window for Monitors", width=400, height=300)
        time.sleep(1)
        window = get_finder().get_window_by_title("Test Window for Monitors")
        assert window is not None
        yield window
    finally:
        creator.cleanup()


def test_get_all_monitors_returns_monitor_geometry():
    monitors = get_monitors()

    assert isinstance(monitors, Monitors)
    result = monitors.get_all_monitors()
    assert isinstance(result, list)
    assert result
    for monitor in result:
        assert isinstance(monitor, Monitor)
        assert isinstance(monitor.origin, Point)
        assert isinstance(monitor.size, Size)
        assert monitor.size.width > 0
        assert monitor.size.height > 0
        assert isinstance(monitor.work_origin, Point)
        assert isinstance(monitor.work_size, Size)
        assert monitor.work_size.width > 0
        assert monitor.work_size.height > 0


def test_get_monitor_returns_monitor_for_window(test_window):
    monitors = get_monitors()
    all_monitors = monitors.get_all_monitors()
    monitor = monitors.get_monitor(test_window)

    assert isinstance(monitor, Monitor)
    assert isinstance(monitor.origin, Point)
    assert isinstance(monitor.size, Size)
    assert monitor.size.width > 0
    assert monitor.size.height > 0
    assert isinstance(monitor.work_origin, Point)
    assert isinstance(monitor.work_size, Size)
    assert monitor.work_size.width > 0
    assert monitor.work_size.height > 0

    bounds = test_window.get_points()
    window_left = bounds.left_top.x
    window_top = bounds.left_top.y
    window_right = bounds.right_bottom.x
    window_bottom = bounds.right_bottom.y

    def intersection_area(candidate):
        width = max(
            0,
            min(window_right, candidate.origin.x + candidate.size.width)
            - max(window_left, candidate.origin.x),
        )
        height = max(
            0,
            min(window_bottom, candidate.origin.y + candidate.size.height)
            - max(window_top, candidate.origin.y),
        )
        return width * height

    selected_area = intersection_area(monitor)
    assert selected_area > 0
    assert selected_area == max(intersection_area(candidate) for candidate in all_monitors)


def test_relative_move_and_resize_default_match_explicit_desktop_mode(test_window):
    desktops = get_desktops()
    desktop = desktops.get_desktop(test_window)
    point = RelativePoint(0.25, 0.25)
    size = RelativeSize(0.5, 0.5)
    expected = Point(
        desktop.work_origin.x + int(desktop.work_size.width * 0.25 + 0.5),
        desktop.work_origin.y + int(desktop.work_size.height * 0.25 + 0.5),
    )
    expected_size = Size(
        int(desktop.work_size.width * 0.5 + 0.5),
        int(desktop.work_size.height * 0.5 + 0.5),
    )
    old_point = test_window.get_points().left_top
    old_size = test_window.get_size()

    try:
        test_window.move(point)
        test_window.resize(size)
        time.sleep(0.5)
        default_result = test_window.get_points().left_top
        default_size_result = test_window.get_size()
        test_window.move(point, use_monitor=False)
        test_window.resize(size, use_monitor=False)
        time.sleep(0.5)
        explicit_false_result = test_window.get_points().left_top
        explicit_false_size_result = test_window.get_size()

        assert default_result == expected
        assert explicit_false_result == expected
        assert default_size_result == expected_size
        assert explicit_false_size_result == expected_size
    finally:
        test_window.move(old_point)
        test_window.resize(old_size)


def test_relative_move_and_resize_can_use_monitor_bounds(test_window):
    monitor = get_monitors().get_monitor(test_window)
    old_point = test_window.get_points().left_top
    old_size = test_window.get_size()
    relative_point = RelativePoint(0.25, 0.25)
    relative_size = RelativeSize(0.5, 0.5)
    expected_point = Point(
        monitor.origin.x + int(monitor.size.width * 0.25 + 0.5),
        monitor.origin.y + int(monitor.size.height * 0.25 + 0.5),
    )
    expected_size = Size(
        int(monitor.size.width * 0.5 + 0.5),
        int(monitor.size.height * 0.5 + 0.5),
    )

    try:
        test_window.move(relative_point, use_monitor=True)
        test_window.resize(relative_size, use_monitor=True)
        time.sleep(0.5)

        assert test_window.get_points().left_top == expected_point
        assert test_window.get_size() == expected_size
    finally:
        test_window.move(old_point)
        test_window.resize(old_size)
