# SPDX-License-Identifier: GPL-3.0-only
# the pressure beside each wheel drawn as pictures, so that its figures have the size we pick
from PIL import Image, ImageDraw

from draw import font, GRAY, WHITE
from shapes import Pen, outlined
import car_art

PILL = (88, 30)
PILL_TOPS = (268, 8)  # below the wheels of the near side, above those of the far side
# tenths of a bar with a picture of their own: every low one, and every one that need not be low
LOW_VALUES, VALUES = range(10, 36), range(18, 41)
LEADER, RED = "#8b95a3", "#e5484d"
FILL, RED_FILL = (16, 20, 28, 235), (72, 12, 14, 235)


# the words of a wheel's pictures in the order the page counts them, and whether they are shown in red
def words():
    yield "--", False
    yield "<1.0", True
    for tenths in LOW_VALUES:
        yield f"{tenths // 10}.{tenths % 10}", True
    for tenths in VALUES:
        yield f"{tenths // 10}.{tenths % 10}", False
    yield ">4.0", True


def pill_at(wheel):
    near = car_art.HUBS[wheel][1] > 150
    return car_art.HUBS[wheel][0] - PILL[0]//2, PILL_TOPS[0 if near else 1]


# the leader to the hub and the empty pill, on a page of its own
def frame(wheel, low):
    image = Image.new("RGBA", car_art.PAGE)
    color = RED if low else LEADER
    x, hub = car_art.HUBS[wheel]
    left, top = pill_at(wheel)
    leader = Pen(*car_art.PAGE, color, 1.2)
    leader.line((x, top if top > hub else top + PILL[1]), (x, hub))
    leader.dot(x, hub, 3)
    image.alpha_composite(leader.result())
    shape = Pen(*PILL)
    shape.draw.rounded_rectangle([0, 0, PILL[0]*4 - 1, PILL[1]*4 - 1], 32, RED_FILL if low else FILL)
    image.alpha_composite(shape.result(), (left, top))
    image.alpha_composite(outlined(*PILL, 8, color if low else "#6b7480", 1.5), (left, top))
    return image


def number(image, wheel, text, low):
    draw = ImageDraw.Draw(image)
    left, top = pill_at(wheel)
    figures, unit = font(25, "Bold"), font(17)
    wide = figures.getlength(text) + 6 + unit.getlength("bar")
    x, baseline = left + (PILL[0] - wide)/2, top + 24
    draw.text((x, baseline), text, "#ff9a90" if low else WHITE, font=figures, anchor="ls")
    draw.text((x + figures.getlength(text) + 6, baseline), "bar", "#ff9a90" if low else GRAY, font=unit, anchor="ls")


# every picture of one wheel; the front left one also carries the badge of the closed bonnet
def pictures(wheel):
    frames = {low: frame(wheel, low) for low in (False, True)}
    if wheel == 0:
        for low in frames:
            car_art.with_badge(frames[low])
    for text, low in words():
        image = frames[low].copy()
        number(image, wheel, text, low)
        yield image
