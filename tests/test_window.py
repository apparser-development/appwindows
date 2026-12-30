import time
import sys
import os
import logging
import subprocess
import ctypes
import ctypes.util

import numpy as np
import pytest

from appwindows import get_finder
from appwindows.geometry import Point, Size
from appwindows.exceptions import WindowDoesNotValidException

from window_creators import get_creator

creator = get_creator()
logger = logging.getLogger()


@pytest.fixture
def test_window():
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return None
    creator.create_window("Test Window for Operations")
    time.sleep(1)
    finder = get_finder()
    window = finder.get_window_by_title("Test Window for Operations")
    assert window is not None
    return window


def test_window_get_title(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    title = test_window.get_title()
    assert isinstance(title, str)
    assert "Test Window for Operations" in title


@pytest.fixture
def state_window():
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        pytest.skip("macOS GitHub Actions does not grant Accessibility permission")
    title = "Window State API Isolated"
    window_creator = get_creator()
    try:
        window_creator.create_window(title)
        yield title, get_finder().get_window_by_title(title), window_creator
    finally:
        window_creator.cleanup()


def test_window_is_active(state_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    title, window, window_creator = state_window
    other_title = f"{title} Other"
    window_creator.create_window(other_title)
    other_window = get_finder().get_window_by_title(other_title)
    if sys.platform == "linux":
        other_id = subprocess.check_output(
            ["xdotool", "search", "--name", f"^{other_title}$"], text=True
        ).splitlines()[-1]
        subprocess.run(["xdotool", "windowraise", other_id], check=True)
        subprocess.run(["xdotool", "windowfocus", other_id], check=True)
        time.sleep(0.2)
        assert window.is_active() is False
        window_id = subprocess.check_output(
            ["xdotool", "search", "--name", f"^{title}$"], text=True
        ).splitlines()[-1]
        subprocess.run(["xdotool", "windowraise", window_id], check=True)
        subprocess.run(["xdotool", "windowfocus", window_id], check=True)
    else:
        other_window.to_foreground()
        time.sleep(0.2)
        assert window.is_active() is False
        window.to_foreground()
    time.sleep(0.2)
    assert window.is_active() is True


@pytest.mark.skipif(sys.platform != "linux", reason="X11 WM_STATE fixture")
def test_window_is_minimized_from_wm_state(state_window):
    title, window, _ = state_window
    window_id = int(subprocess.check_output(
        ["xdotool", "search", "--name", f"^{title}$"],
        text=True,
    ).splitlines()[-1])
    x11_path = ctypes.util.find_library("X11")
    assert x11_path
    x11 = ctypes.CDLL(x11_path)
    x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
    x11.XOpenDisplay.restype = ctypes.c_void_p
    display = x11.XOpenDisplay(None)
    assert display
    try:
        x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
        x11.XInternAtom.restype = ctypes.c_ulong
        x11.XChangeProperty.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong,
            ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.c_int,
        ]
        x11.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
        wm_state = x11.XInternAtom(display, b"WM_STATE", 0)
        values = (ctypes.c_long * 2)(3, 0)  # IconicState, no icon window
        x11.XChangeProperty(
            display, window_id, wm_state, wm_state, 32, 0,
            ctypes.cast(values, ctypes.POINTER(ctypes.c_ubyte)), 2,
        )
        x11.XSync(display, 0)
        assert window.is_minimized() is True

        values[0] = 1  # NormalState
        x11.XChangeProperty(
            display, window_id, wm_state, wm_state, 32, 0,
            ctypes.cast(values, ctypes.POINTER(ctypes.c_ubyte)), 2,
        )
        x11.XSync(display, 0)
        assert window.is_minimized() is False
    finally:
        x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
        x11.XCloseDisplay(display)


@pytest.mark.skipif(sys.platform == "linux", reason="Windows/macOS native minimize state")
def test_window_minimize_state_transitions(state_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    _, window, _ = state_window
    window.set_minimize(True)
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline and window.is_minimized() is not True:
        time.sleep(0.1)
    assert window.is_minimized() is True
    window.set_minimize(False)
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline and window.is_minimized() is not False:
        time.sleep(0.1)
    assert window.is_minimized() is False


def test_window_get_points(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    quad_points = test_window.get_points()
    assert hasattr(quad_points, 'left_top')
    assert hasattr(quad_points, 'right_top')
    assert hasattr(quad_points, 'right_bottom')
    assert hasattr(quad_points, 'left_bottom')

    assert isinstance(quad_points.left_top, Point)
    assert isinstance(quad_points.right_top, Point)
    assert isinstance(quad_points.right_bottom, Point)
    assert isinstance(quad_points.left_bottom, Point)
    logger.info(str(quad_points))


def test_window_get_size(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    appwindows_size = test_window.get_size()
    assert isinstance(appwindows_size, Size)
    assert appwindows_size.width > 0
    assert appwindows_size.height > 0
    logger.info(str(appwindows_size))


def test_window_get_max_size(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    appwindows_size = test_window.get_max_size()
    assert isinstance(appwindows_size, Size)
    assert appwindows_size.width >= 0
    assert appwindows_size.height >= 0
    logger.info(str(appwindows_size))


def test_window_get_min_size(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    appwindows_size = test_window.get_min_size()
    assert isinstance(appwindows_size, Size)
    assert appwindows_size.width >= 0
    assert appwindows_size.height >= 0
    logger.info(str(appwindows_size))


def test_window_get_screenshot(test_window):
    if os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions.")
        return
    screenshot = test_window.get_screenshot()
    assert screenshot is not None
    assert isinstance(screenshot, np.ndarray)
    assert len(screenshot.shape) >= 2


def test_window_move(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    current_points = test_window.get_points()
    current_x = current_points.left_top.x
    current_y = current_points.left_top.y

    new_point = Point(current_x + 50, current_y + 50)
    test_window.move(new_point)

    time.sleep(0.5)
    updated_points = test_window.get_points()
    assert updated_points.left_top.x == current_x + 50
    assert updated_points.left_top.y == current_y + 50


def test_window_resize(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    current_size = test_window.get_size()
    width_append = 100
    height_append = 50
    test_window.resize(Size(current_size.width + width_append, current_size.height + height_append))
    time.sleep(0.5)
    updated_size = test_window.get_size()
    assert updated_size.width == current_size.width + width_append
    assert updated_size.height == current_size.height + height_append


def test_window_close(test_window):
    if sys.platform == "darwin" and os.getenv("GITHUB_ACTIONS") == "true":
        logger.info("The test was cancelled due to lack of permissions in GitHub Actions on MacOS.")
        return
    test_window.close()
    time.sleep(1)

    with pytest.raises(WindowDoesNotValidException):
        test_window.to_background()


def test_close_all():
    creator.cleanup()
