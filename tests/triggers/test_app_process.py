import os
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path
from types import SimpleNamespace

import pytest

import appwindows.triggers as triggers
from appwindows import App, Window
from appwindows.triggers import Handlers, Process
from appwindows.triggers.events import (
    EventAppExited,
    EventAppStarted,
    EventAppWindowAppeared,
    EventAppWindowDisappeared,
    EventTitleChanged,
)


class FakeHandlersNative:
    def __init__(self):
        self.handlers = []

    def _register_handler(self, event_type, callback):
        self.handlers.append((event_type, callback))


class FakeProcessNative:
    def __init__(self):
        self.hidden_target = None

    def start_hidden(self, target):
        self.hidden_target = target


@pytest.mark.parametrize(
    ("event_type", "expected"),
    [
        (EventAppStarted, "EventAppStarted"),
        (EventAppExited, "EventAppExited"),
        (EventAppWindowAppeared, "EventAppWindowAppeared"),
        (EventAppWindowDisappeared, "EventAppWindowDisappeared"),
    ],
)
def test_app_event_classes_have_expected_string(event_type, expected):
    assert str(event_type()) == expected


@pytest.mark.parametrize("target_kind", ["app", "window"])
def test_process_start_hidden_accepts_app_or_window(monkeypatch, target_kind):
    native_process = FakeProcessNative()
    monkeypatch.setattr(triggers, "_get_process", lambda: native_process)
    process = Process(native_process)
    target = App(sys.executable) if target_kind == "app" else object()

    process.start_hidden(target)

    assert native_process.hidden_target is target


def test_handlers_registers_app_and_window_dependencies(monkeypatch):
    native_handlers = FakeHandlersNative()
    monkeypatch.setattr(triggers, "_Handlers", lambda: native_handlers)
    handlers = Handlers()
    app = object()
    window = object()
    received = []

    @handlers.register(EventAppStarted)
    def on_started(current_app: App) -> None:
        received.append(("started", current_app))

    @handlers.register(EventAppWindowAppeared)
    def on_window_appeared(current_app: App, current_window: Window) -> None:
        received.append(("appeared", current_app, current_window))

    @handlers.register(EventTitleChanged)
    def on_title_changed(current_app: App, current_window: Window) -> None:
        received.append(("title", current_app, current_window))

    for (event_type, dispatch), event in zip(
        native_handlers.handlers,
        (EventAppStarted(), EventAppWindowAppeared(), EventTitleChanged()),
    ):
        context = SimpleNamespace(app=app, window=window)
        dispatch(context, event)

    assert received == [
        ("started", app),
        ("appeared", app, window),
        ("title", app, window),
    ]


def _executable(path: Path, body: str) -> Path:
    path.write_text(f"#!/bin/sh\n{body}\n", encoding="utf-8")
    path.chmod(0o755)
    return path


@pytest.mark.skipif(sys.platform == "win32", reason="POSIX executable fixture")
def test_app_process_reports_start_and_exit_and_finishes(tmp_path):
    sleep = shutil.which("sleep")
    if sleep is None:
        pytest.skip("sleep executable is unavailable")

    app = App(str(_executable(tmp_path / "trigger-app", f'exec "{sleep}" 60')))
    process = Process(triggers._get_process())
    events = []
    changed = threading.Event()
    handlers = Handlers()

    def record(event_name, current_app):
        events.append((event_name, current_app))
        changed.set()

    @handlers.register(EventAppStarted)
    def on_started(current_app: App) -> None:
        record("started", current_app)

    @handlers.register(EventAppExited)
    def on_exited(current_app: App) -> None:
        record("exited", current_app)

    process.add_handlers(handlers)
    try:
        # The app observer is attached before launch; it sees the launch edge
        # and the subsequent root-process exit without a window being present.
        process.start_hidden(app)
        app.start()
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline and not any(name == "started" for name, _ in events):
            changed.wait(0.1)
            changed.clear()
        assert any(name == "started" and observed is app for name, observed in events)

        app.stop()
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline and not any(name == "exited" for name, _ in events):
            changed.wait(0.1)
            changed.clear()
        assert [(name, observed) for name, observed in events] == [
            ("started", app),
            ("exited", app),
        ]

        # Exited ends the app watcher, so restarting this process observer is
        # possible and does not leave a worker thread behind.
        process.start_hidden(app)
    finally:
        app.stop()
        process.stop()


@pytest.mark.skipif(sys.platform != "linux", reason="yad and xdotool require X11")
def test_app_process_tracks_window_events_for_all_app_windows(tmp_path):
    yad = shutil.which("yad")
    xdotool = shutil.which("xdotool")
    if yad is None or xdotool is None or not os.environ.get("DISPLAY"):
        pytest.skip("yad, xdotool, and an X display are required")

    prefix = "appwindows-trigger-multi-window"
    first_title = f"{prefix}-one"
    second_title = f"{prefix}-two"
    executable = _executable(
        tmp_path / "multi-window-app",
        f'''"{yad}" --title "{first_title}" --text fixture --button Close:0 &
first=$!
"{yad}" --title "{second_title}" --text fixture --button Close:0 &
second=$!
trap 'kill "$first" "$second" 2>/dev/null; wait "$first" 2>/dev/null; wait "$second" 2>/dev/null' TERM INT
wait''',
    )
    app = App(str(executable))
    app_process = Process(triggers._get_process())
    appeared_pids = set()
    title_changes = []
    changed = threading.Event()
    app_handlers = Handlers()

    @app_handlers.register(EventAppWindowAppeared)
    def on_window_appeared(current_app: App, window: Window) -> None:
        assert current_app is app
        appeared_pids.add(window.get_process_id())
        changed.set()

    @app_handlers.register(EventTitleChanged)
    def on_app_title_changed(current_app: App, window: Window) -> None:
        assert current_app is app
        title_changes.append((window.get_process_id(), window.get_title()))
        changed.set()

    app_process.add_handlers(app_handlers)
    window_process = None
    try:
        app_process.start_hidden(app)
        app.start()
        deadline = time.monotonic() + 10
        windows = []
        while time.monotonic() < deadline:
            windows = app.get_windows()
            if {window.get_title() for window in windows} >= {first_title, second_title}:
                break
            time.sleep(0.1)
        assert {window.get_title() for window in windows} >= {first_title, second_title}
        expected_pids = {window.get_process_id() for window in windows}
        assert len(expected_pids) == 2
        expected_titles = {
            window.get_process_id(): window.get_title() for window in windows
        }

        deadline = time.monotonic() + 5
        while time.monotonic() < deadline and appeared_pids != expected_pids:
            changed.wait(0.1)
            changed.clear()
        assert appeared_pids == expected_pids

        for title in (first_title, second_title):
            window_id = subprocess.check_output(
                [xdotool, "search", "--name", f"^{title}$"],
                text=True,
                timeout=2,
            ).splitlines()[0]
            subprocess.run(
                [xdotool, "set_window", "--name", f"{title}-changed", window_id],
                check=True,
                timeout=2,
            )

        deadline = time.monotonic() + 5
        while time.monotonic() < deadline and {
            title for _, title in title_changes
        } != {f"{first_title}-changed", f"{second_title}-changed"}:
            changed.wait(0.1)
            changed.clear()
        assert set(title_changes) == {
            (pid, f"{title}-changed") for pid, title in expected_titles.items()
        }

        app_process.stop()
        window_events = []
        window_changed = threading.Event()
        window_handlers = Handlers()

        @window_handlers.register(EventAppStarted)
        def on_unexpected_app_started() -> None:
            window_events.append("app_started")
            window_changed.set()

        @window_handlers.register(EventTitleChanged)
        def on_window_title_changed(window: Window) -> None:
            window_events.append(window.get_title())
            window_changed.set()

        window_process = Process(triggers._get_process())
        window_process.add_handlers(window_handlers)
        target_window = app.get_windows()[0]
        target_title = target_window.get_title()
        window_process.start_hidden(target_window)
        target_id = subprocess.check_output(
            [xdotool, "search", "--name", f"^{target_title}$"],
            text=True,
            timeout=2,
        ).splitlines()[0]
        subprocess.run(
            [xdotool, "set_window", "--name", f"{target_title}-window-mode", target_id],
            check=True,
            timeout=2,
        )
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline and f"{target_title}-window-mode" not in window_events:
            window_changed.wait(0.1)
            window_changed.clear()
        assert f"{target_title}-window-mode" in window_events
        assert "app_started" not in window_events
    finally:
        try:
            if window_process is not None:
                window_process.stop()
        finally:
            try:
                app_process.stop()
            finally:
                app.stop()
