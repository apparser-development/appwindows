import math

import pytest

from appwindows.exceptions import InvalidSizeException
from appwindows.geometry import Point, RelativePoint, RelativeSize, Size


def test_relative_point_converts_with_origin_and_rounding():
    point = RelativePoint(0.25, 0.75).to_absolute(Size(101, 51), Point(10, -5))

    assert point == Point(35, 33)


def test_relative_point_rounds_half_away_from_zero():
    point = RelativePoint(0.5, -0.5).to_absolute(Size(3, 3))

    assert point == Point(2, -2)


@pytest.mark.parametrize(
    "x, y, expected_x, expected_y",
    [(-0.5, 1.5, -10, 15), (2.0, -2.0, 40, -20)],
)
def test_relative_point_allows_finite_coordinates_outside_unit_interval(
    x, y, expected_x, expected_y
):
    point = RelativePoint(x, y).to_absolute(Size(20, 10))

    assert point == Point(expected_x, expected_y)


def test_relative_point_rejects_nonfinite_coordinates():
    for value in (math.nan, math.inf, -math.inf):
        with pytest.raises(ValueError):
            RelativePoint(value, 0)
        with pytest.raises(ValueError):
            RelativePoint(0, value)


def test_relative_point_rejects_conversion_overflow():
    with pytest.raises(OverflowError):
        RelativePoint(1e308, 0).to_absolute(Size(2, 2))
    with pytest.raises(OverflowError):
        RelativePoint(1, 0).to_absolute(Size(2, 2), Point(2**31 - 1, 0))


def test_relative_size_converts_and_rounds():
    size = RelativeSize(0.255, 0.745).to_absolute(Size(200, 100))

    assert size == Size(51, 75)


def test_relative_size_rounds_half_away_from_zero():
    size = RelativeSize(0.5, 0.5).to_absolute(Size(3, 5))

    assert size == Size(2, 3)


@pytest.mark.parametrize(
    "width, height, expected_width, expected_height",
    [(1.5, 1.5, 30, 15), (2.0, 0.5, 40, 5)],
)
def test_relative_size_allows_finite_dimensions_outside_unit_interval(
    width, height, expected_width, expected_height
):
    size = RelativeSize(width, height).to_absolute(Size(20, 10))

    assert size == Size(expected_width, expected_height)


def test_relative_size_rejects_nonfinite_dimensions():
    for value in (math.nan, math.inf, -math.inf):
        with pytest.raises(ValueError):
            RelativeSize(value, 1)
        with pytest.raises(ValueError):
            RelativeSize(1, value)


def test_relative_size_rejects_overflow_and_nonpositive_results():
    with pytest.raises(OverflowError):
        RelativeSize(1e308, 1).to_absolute(Size(2, 2))
    with pytest.raises(InvalidSizeException):
        RelativeSize(0, 1).to_absolute(Size(100, 100))
    with pytest.raises(InvalidSizeException):
        RelativeSize(0.001, 1).to_absolute(Size(100, 100))


def test_relative_size_accepts_negative_dimension_but_conversion_is_invalid():
    relative_size = RelativeSize(-0.5, 1.0)

    assert relative_size.width == -0.5
    with pytest.raises(InvalidSizeException):
        relative_size.to_absolute(Size(20, 10))
