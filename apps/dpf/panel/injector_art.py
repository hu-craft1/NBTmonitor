# SPDX-License-Identifier: GPL-3.0-only
# as many injectors on the rail as the engine has cylinders, composed from the render of four
from PIL import Image

SPACING = 76  # between the needles, and so between the boxes under them
# the middle of each box, under its needle: six of them, four cylinders use the four in the middle
BOXES = tuple(315 + SPACING*i for i in range(6))
CENTRE = (514, 116)  # of the composed picture on the page, the same for four and six
# in the render: an injector with its pipe around its needle, a stretch of bare rail, and the rail's two ends
INJECTOR, NEEDLE = (131, 207), 36
RAIL, PLAIN, ENDS = 27, (140, 170), ((44, 60), (364, 396))


def boxes(cylinders):
    first = (len(BOXES) - cylinders) // 2
    return BOXES[first:first + cylinders]


def row(render, cylinders):
    width = (cylinders - 1)*SPACING + 90
    image = Image.new("RGBA", (width, render.height))
    left, right = width - (ENDS[1][1] - ENDS[1][0]), ENDS[0][1] - ENDS[0][0]
    image.paste(render.crop((PLAIN[0], 0, PLAIN[1], RAIL)).resize((left - right, RAIL)), (right, 0))
    injector = render.crop((INJECTOR[0], 22, INJECTOR[1], render.height))
    for i in range(cylinders):
        image.paste(injector, (i*SPACING, 22))
    for (start, end), at in zip(ENDS, (0, left)):
        image.paste(render.crop((start, 0, end, RAIL)), (at, 0))
    return image
