import time
import logging
import sys
import os
import subprocess

import pytest

from appwindows import get_finder
from appwindows.exceptions import WindowDoesNotFoundException

from window_creators import get_creator

logger = logging.getLogger()

creator = get_creator()


@pytest.fixture
def finder():
    return get_finder()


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


def test_get_os_info(finder):
    os_info = finder.get_os()
    assert isinstance(os_info, str)
    assert len(os_info) > 0


def test_cleanup():
    creator.cleanup()
