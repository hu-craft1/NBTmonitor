# SPDX-License-Identifier: GPL-3.0-only
# the pressure at each corner of the car drawn as pictures: a pill, green while the tyre is good and red when low
from PIL import Image, ImageChops, ImageDraw

from draw import font

PILL = (96, 42)
# where the pill of the front left, front right, rear left and rear right wheel stands on the page: the front wheels
# in the left column and the rear ones in the right one, the far side of the car above
PILLS = ((311, 207), (311, 49), (922, 207), (922, 49))
FIGURE, UNITS, GAP, BASELINE = font(32, "Bold"), font(19), 4, 32
GOOD, LOW, NONE = (48, 232, 128), (255, 72, 60), (107, 116, 128)
FILL, UNIT = (16, 22, 32), (170, 176, 186)
# tenths of a bar with a picture of their own: every low one, and every one that need not be low
LOW_VALUES, VALUES = range(10, 36), range(18, 41)


# the words of a wheel's pictures in the order the page counts them, and their colour
def words():
    yield "--", NONE
    yield "<1.0", LOW
    for tenths in LOW_VALUES:
        yield f"{tenths // 10}.{tenths % 10}", LOW
    for tenths in VALUES:
        yield f"{tenths // 10}.{tenths % 10}", GOOD
    yield ">4.0", GOOD


# a colour part of the way from the pill's own: the few in between keep the many pictures small
def blend(colour, part):
    return tuple(round(c*part + f*(1 - part)) for c, f in zip(colour, FILL)) + (255,)


# where a rounded box of the pill's size, drawn in by so many quarter pixels, covers a pixel
def covered(inset, radius):
    big = Image.new("L", (PILL[0]*4, PILL[1]*4))
    ImageDraw.Draw(big).rounded_rectangle([inset, inset, big.width - 1 - inset, big.height - 1 - inset], radius, 255)
    return big.resize(PILL, Image.Resampling.BOX).point(lambda v: 255 if v >= 128 else 0)


# words with their edges in one step between the ink and the fill
def write(image, x, words, face, anchor, ink):
    mask = Image.new("L", PILL)
    ImageDraw.Draw(mask).text((x, BASELINE), words, 255, font=face, anchor=anchor)
    for part, low, high in ((0.5, 64, 191), (1, 192, 255)):
        image.paste(blend(ink, part), (0, 0), mask.point(lambda v: 255 if low <= v <= high else 0))


def pill(text, colour):
    shape = covered(0, 44)
    image = Image.new("RGBA", PILL)
    image.paste(FILL + (255,), (0, 0), shape)
    image.paste(colour + (255,), (0, 0), ImageChops.subtract(shape, covered(10, 34)))
    middle = round((PILL[0] + FIGURE.getlength(text) - GAP - UNITS.getlength("bar"))/2)  # figure and unit, centred
    write(image, middle, text, FIGURE, "rs", (255, 255, 255) if colour == NONE else colour)
    write(image, middle + GAP, "bar", UNITS, "ls", UNIT)
    return image


def pills():
    return [pill(text, colour) for text, colour in words()]
