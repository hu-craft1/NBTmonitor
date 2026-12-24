# SPDX-License-Identifier: GPL-3.0-only
# the moving layer of the filter: clean gas leaving the pipe, and the honeycomb glowing in a regeneration
from math import sin

from PIL import Image, ImageDraw, ImageFilter

import honeycomb
import pages_art as art
from shapes import K, fewer_shades

OUTLET = (734, 80)  # above the end of the pipe on the right
# the walls and their highlights over one pulse of a regeneration, from dull red to light red-orange and back
PULSE = (((150, 8, 2), (232, 44, 28)), ((200, 20, 6), (255, 80, 46)),
         ((250, 64, 14), (255, 148, 92)), ((190, 18, 6), (250, 74, 44)))


def canvas():
    return Image.new("RGBA", (art.MOVING[0]*K, art.MOVING[1]*K))


# a page position on the enlarged moving layer
def at(x, y):
    return ((x - art.MOVING_AT[0])*K, (y - art.MOVING_AT[1])*K)


def dot(image, x, y, radius, color):
    spot = Image.new("RGBA", image.size)
    ImageDraw.Draw(spot).ellipse([*at(x - radius, y - radius), *at(x + radius, y + radius)], fill=color)
    image.alpha_composite(spot)


# three puffs above the pipe, a quarter step further with each phase
def puffs(phase):
    layer = canvas()
    for n in range(3):
        t = (n + phase/4)/3
        dot(layer, OUTLET[0] + 5*t + 1.5*sin(n*2.1), OUTLET[1] - 30*t, 3.5 + 4*t, (206, 214, 226, int(175*(1 - t))))
    return layer.filter(ImageFilter.GaussianBlur(K*1.4)).resize(art.MOVING, Image.Resampling.LANCZOS)


def soot(frames=4):
    for phase in range(frames):
        yield fewer_shades(puffs(phase), 16, 16)


# nothing lies over the honeycomb: it is the honeycomb itself that turns hot
def burn():
    box = honeycomb.window()
    place = (honeycomb.AT[0] - art.MOVING_AT[0] + box[0], honeycomb.AT[1] - art.MOVING_AT[1] + box[1])
    for phase, tones in enumerate(PULSE):
        image = puffs(phase)
        image.alpha_composite(honeycomb.recoloured(*tones).crop(box), place)
        yield fewer_shades(image, 24, 12)
