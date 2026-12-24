# SPDX-License-Identifier: GPL-3.0-only
# the gearbox page: two tall cards for the clutches beside the picture, their figures written as texts
from PIL import Image

from draw import font, label, WHITE
from shapes import fewer_shades, outlined
from scene import CAPTION, LINE

TITLES = ("Clutch fill pressures", "Rapid fill times")
CLUTCHES = "ABCDE"
TOP, HEIGHT = 16, 316
ROW, STEP = 105, 49  # the baseline of the first clutch and the distance to the next
# the left of each card and its width, in full and in split screen
CARDS = {False: ((18, 300), (706, 300)), True: ((18, 320), (352, 320))}
FIGURE, ROOM = 134, 96  # where a figure starts in its card and the width it has
UNITS = (("mbar", 90), ("ms", 70))  # of each card, and how far right of the figure it stands


def backdrop(split):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    for title, (left, width), (unit, after) in zip(TITLES, CARDS[split], UNITS):
        image.alpha_composite(outlined(width, HEIGHT, 14, LINE), (left, TOP))
        label(image, title, left + 20, TOP + 40, 30, 0, WHITE)
        image.alpha_composite(Image.new("RGBA", (width - 40, 2), (107, 116, 128, 140)), (left + 20, TOP + 56))
        for i, clutch in enumerate(CLUTCHES):
            label(image, "Clutch " + clutch, left + 20, ROW + STEP*i, 28, 0, CAPTION)
            label(image, unit, left + FIGURE + after, ROW + STEP*i + 2, 24, 0, CAPTION)
    assert font(28).getlength("Clutch A") < FIGURE - 24
    return fewer_shades(image, 20, 10)


# for each figure its left in full screen, its left in split screen and the top of its row
def figures():
    for (full, _), (split, _) in zip(CARDS[False], CARDS[True]):
        for i in range(len(CLUTCHES)):
            yield full + FIGURE, split + FIGURE, ROW + STEP*i - 31
