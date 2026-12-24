# SPDX-License-Identifier: GPL-3.0-only
# the fault table's backdrop, the pills of a regeneration's state and the notices over a page
from math import cos, radians, sin

from PIL import Image, ImageDraw

from draw import font, label, GRAY, WHITE
from shapes import Pen, fewer_shades, gradient, outlined

SLOT, SIZE = (272, 0), (480, 298)  # the picture's slot on the page
LINE = "#6b7480"
# where the columns of the table start, and the top of its rows
COLUMNS = (40, 200, 860)
ROWS = (48, 100, 152, 204, 256)


def faults_backdrop(split):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    if split:
        label(image, "Fault codes are shown on the full screen.", 40, 70, 28, 0, GRAY)
        return fewer_shades(image, 20, 10)
    for name, x in zip(("Code", "Description", "Status"), COLUMNS):
        label(image, name, x, 37, 23, 0, GRAY)
    for top in ROWS:
        image.alpha_composite(outlined(988, 44, 9, LINE), (18, top))
    return fewer_shades(image, 20, 10)


def rounded_fill(width, height, radius, color):
    shape = Pen(width, height)
    shape.draw.rounded_rectangle([0, 0, width*4 - 1, height*4 - 1], radius*4, color)
    return shape.result()


def flame(pen, cx, cy, size):
    points = ((0, -10), (3.5, -5), (7, -1), (8, 4), (5.5, 8.5), (0, 10), (-5.5, 8.5), (-8, 4), (-6.5, -1),
              (-4, -4), (-2.5, 0), (-0.5, -4))
    pen.outline(*((cx + x*size, cy + y*size) for x, y in points))


def mark(state):
    pen = Pen(26, 26, {"off": "#7c8591", "on": "#ffd9c2", "blocked": "#ff8f84"}[state], 2.0)
    if state == "on":
        flame(pen, 13, 13, 1.1)
    elif state == "blocked":
        pen.rounded(((5, 12), (21, 24)), 2.5)
        pen.arc(13, 11, 6, 180, 360)
        pen.line((7, 11), (7, 12))
        pen.line((19, 11), (19, 12))
        pen.dot(13, 18, 2)
    else:
        pen.dot(13, 13, 5)
    return pen.result()


# under the soot load: not running, running, blocked
def regeneration_pill(state):
    text = {"off": "Regeneration not running", "on": "Regeneration running", "blocked": "Regeneration blocked"}[state]
    width = round(font(24, "Bold").getlength(text)) + 66
    image = Image.new("RGBA", SIZE)
    left, top = 512 - width//2 - SLOT[0], 262
    fill = rounded_fill(width, 34, 17, {"off": (16, 20, 28, 220), "on": (168, 30, 16, 255),
                                        "blocked": (70, 12, 14, 220)}[state])
    if state == "on":
        shaded = gradient(width, 34, (214, 44, 22), (128, 18, 10))
        shaded.putalpha(fill.getchannel("A"))
        fill = shaded
    image.alpha_composite(fill, (left, top))
    edge = {"off": LINE, "on": "#ff9a5a", "blocked": "#e5484d"}[state]
    image.alpha_composite(outlined(width, 34, 17, edge, 1.8), (left, top))
    image.alpha_composite(mark(state), (left + 14, top + 4))
    color = {"off": "#c3cad3", "on": WHITE, "blocked": "#ff8f84"}[state]
    ImageDraw.Draw(image).text((left + 50, top + 26), text, color, font=font(24, "Bold"), anchor="ls")
    return fewer_shades(image, 20, 10)


def notice(title, lines, button=None, edge="#ff9a5a"):
    image = Image.new("RGBA", SIZE)
    image.alpha_composite(rounded_fill(480, 190, 14, (17, 21, 30, 255)), (0, 78))
    image.alpha_composite(outlined(480, 190, 14, edge, 2.4), (0, 78))
    draw = ImageDraw.Draw(image)
    draw.text((240, 122), title, WHITE, font=font(30, "Bold"), anchor="ms")
    for i, line in enumerate(lines):
        draw.text((240, 158 + 29*i), line, "#aab2bd", font=font(23), anchor="ms")
    if button:
        image.alpha_composite(rounded_fill(320, 40, 8, (168, 26, 18, 255)), (80, 214))
        image.alpha_composite(outlined(320, 40, 8, edge, 1.6), (80, 214))
        draw.text((240, 242), button, WHITE, font=font(23, "Bold"), anchor="ms")
    return fewer_shades(image, 20, 10)


# in the order of the page code: ask to clear, clearing
def notices():
    yield notice("Clear all fault codes?", ("They are deleted from the engine control unit.",
                                            "A fault that is still there comes back."), "Press again to confirm")
    yield notice("Clearing the fault codes", ("The list is read again in a moment.",), edge=LINE)
