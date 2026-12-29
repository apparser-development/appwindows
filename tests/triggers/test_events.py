import pytest

from appwindows.triggers.events import Event, EventClosed, EventMoved, EventResized


@pytest.mark.parametrize(
    ("event_type", "expected"),
    [
        (EventMoved, "EventMoved"),
        (EventResized, "EventResized"),
        (EventClosed, "EventClosed"),
    ],
)
def test_event_classes_have_expected_string(event_type, expected):
    assert str(event_type()) == expected


def test_event_base_cannot_be_instantiated():
    with pytest.raises(TypeError):
        Event()
