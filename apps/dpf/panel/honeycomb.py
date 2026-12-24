# SPDX-License-Identifier: GPL-3.0-only
# the filter of the DPF page: its picture and the part of its honeycomb that a soot load colours
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

from parts import after_value
from shapes import fewer_shades

HERE = Path(__file__).resolve().parent
SIZE = (456, 280)  # the filter's picture on the page, with the percentage and its caption below the filter
AT = (284, 8)  # its place on the page
PERCENT_AT = (113, 242)  # left edge and baseline of the percentage on the picture


def render(name, mode):
    image = Image.new(mode, SIZE)
    image.paste(Image.open(HERE / f"renders/{name}.png").convert(mode), (0, 0))
    return image


# where the honeycomb shows behind the window of the render
def window_mask():
    return render("dpf-window", "L")


def window():
    return window_mask().point(lambda a: 255 if a > 127 else 0).getbbox()


def photo():
    image = render("dpf", "RGBA")
    return fewer_shades(image, 20, 10)


def blank():
    return Image.new("RGBA", SIZE)


# blue up to 40 %, amber up to 80 %, then red: the colour of the walls and of their highlights
def tint(level):
    if level < 5:
        return (30, 140, 255), (200, 236, 255)
    if level < 9:
        return (255, 158, 0), (255, 236, 160)
    return (240, 36, 24), (255, 180, 160)


# the honeycomb itself in another colour: its holes stay as dark as they are and its walls take the colour
def recoloured(main, pale):
    black, dim = (5, 5, 7), tuple(c//5 for c in main)
    stops = ((0, black), (40, black), (80, dim), (160, main), (255, pale))

    def tone(value, channel):
        for (low, first), (high, second) in zip(stops, stops[1:]):
            if value <= high:
                return round(first[channel] + (second[channel] - first[channel])*(value - low)/(high - low))

    grey = photo().convert("L").point(lambda v: min(255, v*6//5 + 16)//32*32 + 8)
    image = Image.merge("RGB", [grey.point([tone(v, c) for v in range(256)]) for c in range(3)]).convert("RGBA")
    image.putalpha(window_mask())
    return image


# the wall of the honeycomb nearest to the level's share of the window, so that the colour ends on a wall
def front(level, steps=10):
    left, top, right, bottom = window()
    columns = photo().convert("L").crop((left, top + 24, right, bottom - 24))
    means = list(columns.resize((right - left, 1), Image.Resampling.BOX).getdata())
    wanted = round((right - left)*level/steps)
    if level >= steps:
        return right
    near = range(max(0, wanted - 4), min(len(means), wanted + 5))
    return left + max(near, key=lambda x: means[x]) + 1


def overlay(level, steps=10):
    image = Image.new("RGBA", SIZE)
    if level:
        lit = recoloured(*tint(level))
        reach = Image.new("L", SIZE)
        ImageDraw.Draw(reach).rectangle([0, 0, front(level, steps), SIZE[1]], 255)
        lit.putalpha(ImageChops.multiply(reach, lit.getchannel("A")))
        image.alpha_composite(lit)
    image = fewer_shades(image)
    after_value(image, (PERCENT_AT[0] + 3*32 + 4, PERCENT_AT[1]), "%", 44, "Soot load")
    return image


def overlays(steps=10):
    for level in range(steps+1):
        yield overlay(level, steps)
