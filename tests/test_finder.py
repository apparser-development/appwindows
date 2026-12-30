import time
import logging
import sys
import os
import subprocess

import pytest

from appwindows import get_finder
from appwindows.geometry import Point
from appwindows.exceptions import WindowDoesNotFoundException

from window_creators import get_creator

logger = logging.getLogger()

creator = get_creator()


@pytest.fixture
def finder():
    return get_finder()


def focus_test_window(title):
    if sys.platform == "linux":
        deadline = time.monotonic() + 10
        window_ids = []
        while time.monotonic() < deadline:
            result = subprocess.run(
                ["xdotool", "search", "--name", f"^{title}$"],
                text=True,
                capture_output=True,
                check=False,
            )
            if result.returncode == 0 and result.stdout.strip():
                window_ids = result.stdout.splitlines()
                break
            time.sleep(0.1)
        assert window_ids, f"Timed out waiting for X11 window {title!r}"
        window_id = window_ids[-1]
        subprocess.run(["xdotool", "windowraise", window_id], check=True)
        subprocess.run(["xdotool", "windowfocus", window_id], check=True)
    else:
        target = get_finder().get_window_by_title(title)
        target.to_foreground()


def wait_for_window(finder, title, timeout=10):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            return finder.get_window_by_title(title)
        except WindowDoesNotFoundException:
            time.sleep(0.1)
    raise AssertionError(f"Timed out waiting for Finder window {title!r}")


def center_point(bounds):
    return Point(
        (bounds.left_top.x + bounds.right_bottom.x) // 2,
        (bounds.left_top.y + bounds.right_bottom.y) // 2,
    )


def point_is_inside(bounds, point):
    return (
        bounds.left_top.x <= point.x < bounds.right_bottom.x
        and bounds.left_top.y <= point.y < bounds.right_bottom.y
    )


def test_get_all_windows(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    creator.create_window("Test Window 1")
    time.sleep(1)
    windows = finder.get_all_windows()
    logger.info(windows)
    logger.info(len(windows))
    assert isinstance(windows, list)
    assert len(windows) > 0
    print("Windows getted!")
    found = False
    for window in windows:
        logger.info(window.get_title())
        if "Test Window 1" in window.get_title():
            found = True
            break
    assert found


@pytest.mark.skipif(sys.platform != "linux", reason="yad dialog detection is X11-specific")
def test_get_all_windows_includes_yad_dialog(finder):
    dialog_title = "Finder Regression Yad Dialog"
    dialog_creator = get_creator()
    try:
        dialog_creator.create_window(dialog_title)
        window_id = subprocess.check_output(
            ["xdotool", "search", "--name", f"^{dialog_title}$"],
            text=True,
        ).splitlines()[0]
        subprocess.run(
            [
                "xprop",
                "-id", window_id,
                "-f", "_NET_WM_WINDOW_TYPE", "32a",
                "-set", "_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DIALOG",
            ],
            check=True,
        )

        windows = finder.get_all_windows()

        assert any(window.get_title() == dialog_title for window in windows)
    finally:
        dialog_creator.cleanup()


def test_get_all_titles(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    titles = ["Window A", "Window B", "Window C"]
    creators = []
    try:
        for title in titles:
            last_creator = get_creator()
            creators.append(last_creator)
            last_creator.create_window(title)
        time.sleep(1)
        all_titles = finder.get_all_titles()
        logger.info(all_titles)
        assert isinstance(all_titles, list)
        assert len(all_titles) >= len(titles)

        for title in titles:
            assert any(title in window_title for window_title in all_titles)
    finally:
        for window_creator in creators:
            window_creator.cleanup()


def test_get_window_by_title(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    creator.create_window("Target Window")
    time.sleep(1)

    window = finder.get_window_by_title("Target Window")
    assert window is not None
    assert "Target Window" in window.get_title()


def test_get_window_by_title_substring(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    creator.create_window("Main Application Window")
    time.sleep(1)

    window = finder.get_window_by_title("Application")
    assert window is not None
    assert "Main Application Window" in window.get_title()


def test_get_window_by_title_not_found(finder):
    with pytest.raises(WindowDoesNotFoundException):
        finder.get_window_by_title("NonExistentWindowTitle12345")


def test_get_active_window_returns_active_visible_window(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return

    window_creator = get_creator()
    title = "Finder Active Window Regression"
    try:
        window_creator.create_window(title)
        wait_for_window(finder, title)
        focus_test_window(title)

        window = finder.get_active_window()

        assert window is not None
        assert title in window.get_title()
    finally:
        window_creator.cleanup()


def test_get_window_at_returns_window_containing_point(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return

    window_creator = get_creator()
    title = "Finder Point Lookup Regression"
    width, height = 320, 240
    try:
        window_creator.create_window(title, width=width, height=height)
        target = wait_for_window(finder, title)
        bounds = target.get_points()
        point = center_point(bounds)

        window = finder.get_window_at(point)

        assert window is not None
        assert title in window.get_title()
    finally:
        window_creator.cleanup()


def test_get_window_at_returns_frontmost_overlapping_window(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return

    window_creator = get_creator()
    titles = ["Finder Overlap Back", "Finder Overlap Front"]
    try:
        for title in titles:
            window_creator.create_window(title)
        windows = [wait_for_window(finder, title) for title in titles]

        back_bounds = windows[0].get_points()
        front_bounds = windows[1].get_points()
        point = Point(
            max(back_bounds.left_top.x, front_bounds.left_top.x)
            + (min(back_bounds.right_bottom.x, front_bounds.right_bottom.x)
               - max(back_bounds.left_top.x, front_bounds.left_top.x)) // 2,
            max(back_bounds.left_top.y, front_bounds.left_top.y)
            + (min(back_bounds.right_bottom.y, front_bounds.right_bottom.y)
               - max(back_bounds.left_top.y, front_bounds.left_top.y)) // 2,
        )
        assert point_is_inside(back_bounds, point)
        assert point_is_inside(front_bounds, point)

        focus_test_window(titles[0])
        backmost = finder.get_window_at(point)
        assert backmost is not None
        assert titles[0] in backmost.get_title()

        focus_test_window(titles[1])
        frontmost = finder.get_window_at(point)

        assert frontmost is not None
        assert titles[1] in frontmost.get_title()
    finally:
        window_creator.cleanup()


def test_get_window_at_returns_none_outside_windows(finder):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return

    assert finder.get_window_at(Point(-100000, -100000)) is None


def test_get_os_info(finder):
    os_info = finder.get_os()
    assert isinstance(os_info, str)
    assert len(os_info) > 0


def test_cleanup():
    creator.cleanup()
