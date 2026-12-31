import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import pytest

from appwindows import App, get_finder


def _executable(path: Path, body: str) -> Path:
    path.write_text(f"#!/bin/sh\n{body}\n", encoding="utf-8")
    path.chmod(0o755)
    return path


@pytest.fixture
def long_running_executable(tmp_path):
    if sys.platform == "win32":
        pytest.skip("POSIX executable fixtures use shebang scripts")
    sleep = shutil.which("sleep")
    if sleep is None:
        pytest.skip("sleep executable is unavailable")
    return _executable(tmp_path / "long-running", f'exec "{sleep}" 60')


def test_app_start_stop_and_restart(long_running_executable):
    app = App(str(long_running_executable))

    try:
        assert app.get_windows() == []
        app.start()
        with pytest.raises(RuntimeError, match="already running"):
            app.start()

        app.stop()
        assert app.get_windows() == []
        app.stop()

        app.start()
    finally:
        app.stop()


def test_app_has_no_windows_before_start():
    app = App(sys.executable)
    assert app.get_windows() == []


def test_app_attaches_to_pid_and_does_not_launch_it():
    child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
    app = None
    try:
        app = App(child.pid)
        with pytest.raises(RuntimeError, match="attach|start|running"):
            app.start()
        app.stop()
        assert child.wait(timeout=5) is not None
    finally:
        if child.poll() is None:
            child.terminate()
            child.wait(timeout=5)


@pytest.mark.skipif(sys.platform != "linux", reason="the controlled external window fixture uses yad")
def test_app_attaches_to_window_owner_process():
    if not shutil.which("yad") or not os.environ.get("DISPLAY"):
        pytest.skip("yad and an X display are required")
    from window_creators import get_creator

    creator = get_creator()
    try:
        title = "appwindows-attach-owner-test"
        creator.create_window(title)
        window = get_finder().get_window_by_title(title)
        assert window is not None
        app = App(window)
        windows = app.get_windows()
        assert any(item.get_title() == title for item in windows)
        assert window.get_process_id() in {item.get_process_id() for item in windows}
        with pytest.raises(RuntimeError, match="attach|start|running"):
            app.start()
    finally:
        creator.cleanup()


@pytest.mark.parametrize("pid", [0, -1, 2**31, 2**100, True, False, 1.5, "123"])
def test_app_rejects_invalid_pid(pid):
    with pytest.raises((TypeError, ValueError)):
        App(pid=pid)


def test_app_preserves_path_keyword():
    app = App(path=sys.executable)
    assert app.get_windows() == []


def test_app_instances_of_same_executable_have_independent_lifecycles(long_running_executable):
    first = App(str(long_running_executable))
    second = App(str(long_running_executable))

    try:
        first.start()
        second.start()
        first.stop()

        # Stopping one controller must leave the other controller's child running.
        with pytest.raises(RuntimeError, match="already running"):
            second.start()

        second.stop()
        first.start()
    finally:
        first.stop()
        second.stop()


@pytest.mark.skipif(sys.platform != "linux", reason="the controlled window fixture uses yad")
def test_app_get_windows_filters_by_child_pid_on_each_call(tmp_path):
    yad = shutil.which("yad")
    if yad is None or not os.environ.get("DISPLAY"):
        pytest.skip("yad and an X display are required")

    executable = _executable(
        tmp_path / "window-app",
        f'exec "{yad}" --title "appwindows-pid-filter-fixture" --text fixture --button Close:0',
    )
    first = App(str(executable))
    second = App(str(executable))
    try:
        first.start()
        second.start()
        deadline = time.monotonic() + 10
        first_windows = []
        second_windows = []
        while time.monotonic() < deadline:
            first_windows = first.get_windows()
            second_windows = second.get_windows()
            if first_windows and second_windows:
                break
            time.sleep(0.1)

        assert first_windows, "the first launched yad process did not expose a window"
        assert second_windows, "the second launched yad process did not expose a window"
        assert all("appwindows-pid-filter-fixture" in window.get_title() for window in first_windows + second_windows)
        first_pids = {window.get_process_id() for window in first_windows}
        second_pids = {window.get_process_id() for window in second_windows}
        assert first_pids and second_pids and first_pids.isdisjoint(second_pids)

        first.stop()
        assert first.get_windows() == []
        assert second.get_windows(), "stopping one App must leave the other process's window visible"
    finally:
        first.stop()
        second.stop()


@pytest.mark.skipif(sys.platform != "linux", reason="the controlled window fixture uses yad")
def test_app_get_windows_includes_descendants_and_excludes_unrelated_instance(tmp_path):
    yad = shutil.which("yad")
    if yad is None or not os.environ.get("DISPLAY"):
        pytest.skip("yad and an X display are required")

    title = "appwindows-descendant-window-fixture"
    grandchild = _executable(
        tmp_path / "grandchild-window",
        f'''"{yad}" --title "{title}-grandchild" --text fixture --button Close:0 &
grandchild=$!
trap 'kill "$grandchild" 2>/dev/null; wait "$grandchild" 2>/dev/null' TERM INT
wait''',
    )
    child = _executable(
        tmp_path / "child-window",
        f'''"{yad}" --title "{title}-child" --text fixture --button Close:0 &
child=$!
"{grandchild}" &
grandchild=$!
trap 'kill "$child" "$grandchild" 2>/dev/null; wait "$child" 2>/dev/null; wait "$grandchild" 2>/dev/null' TERM INT
wait''',
    )
    executable = _executable(
        tmp_path / "wrapper-app",
        f'''"{child}" &
child=$!
"{yad}" --title "{title}-root" --text fixture --button Close:0 &
root_window=$!
trap 'kill "$child" "$root_window" 2>/dev/null; wait "$child" 2>/dev/null; wait "$root_window" 2>/dev/null' TERM INT
wait''',
    )
    app = App(str(executable))
    unrelated = App(str(executable))
    try:
        app.start()
        unrelated.start()
        deadline = time.monotonic() + 10
        app_windows = []
        unrelated_windows = []
        while time.monotonic() < deadline:
            app_windows = app.get_windows()
            unrelated_windows = unrelated.get_windows()
            if len(app_windows) >= 3 and len(unrelated_windows) >= 3:
                break
            time.sleep(0.1)

        titles = {window.get_title() for window in app_windows}
        assert titles == {f"{title}-root", f"{title}-child", f"{title}-grandchild"}
        unrelated_titles = {window.get_title() for window in unrelated_windows}
        assert unrelated_titles == titles
        app_pids = {window.get_process_id() for window in app_windows}
        unrelated_pids = {window.get_process_id() for window in unrelated_windows}
        assert len(app_pids) == len(unrelated_pids) == 3
        assert app_pids.isdisjoint(unrelated_pids)
    finally:
        app.stop()
        unrelated.stop()
