import pytest

import appwindows.triggers as triggers
from appwindows.triggers import Handlers, Process, get_process


class FakeProcessNative:
    def __init__(self):
        self.handlers = []
        self.window = None
        self.stopped = False

    def add_handlers(self, handlers):
        self.handlers.append(handlers)

    def start(self, window):
        self.window = window

    def stop(self):
        self.stopped = True


def test_process_forwards_handlers_start_and_stop():
    native_process = FakeProcessNative()
    process = Process(native_process)
    handlers = Handlers()
    window = object()

    process.add_handlers(handlers)
    process.start(window)
    process.stop()

    assert native_process.handlers == [handlers._native]
    assert native_process.window is window
    assert native_process.stopped


def test_process_rejects_non_handlers():
    process = Process(FakeProcessNative())

    with pytest.raises(TypeError, match="handlers must be"):
        process.add_handlers(object())


def test_get_process_returns_process(monkeypatch):
    native_process = FakeProcessNative()
    monkeypatch.setattr(triggers, "_get_process", lambda: native_process)

    process = get_process()

    assert isinstance(process, Process)
    assert process._native is native_process
