# SPDX-License-Identifier: GPL-3.0-only
# pictures as palette images, which take a third of the space: the database has a size limit
from PIL import Image, ImageChops, ImageStat

from shapes import fewer_shades

# few colors keep each of the many pressure pictures small; those with the badge need its blue
PRESSURE_COLORS, BADGE_COLORS = 10, 16
# the large pictures, the car of the welcome page keeping more colors than the rest
LARGE_COLORS, CAR_COLORS, BEAM_SHADES = 96, 128, 32
TYRE_COLORS = LAMP_COLORS = 16
SMALL_COLORS = 64  # digits and marks look the same with them


def quantized(image, colors):
    return image.quantize(colors, Image.Quantize.FASTOCTREE)


# further colors after the first count of them; own holds indices into those, laid where the mask says
def beside(small, count, own, colors, at, mask=None):
    first = small.getpalette("RGBA")[:4*count]
    first += [0]*(4*count - len(first))
    small.paste(Image.frombytes("P", own.size, bytes(index + count for index in own.tobytes())), at, mask)
    small.putpalette(first + colors, "RGBA")
    return small


# a pressure picture; the badge, where there is one, gets colors of its own
def pressure(image, badge):
    small = quantized(fewer_shades(image, 48, 32), PRESSURE_COLORS)
    if not badge:
        return small
    own = quantized(image.crop(badge), BADGE_COLORS)
    return beside(small, PRESSURE_COLORS, own, own.getpalette("RGBA")[:4*BADGE_COLORS], badge[:2])


# a tyre picture; lit indicators get colors of their own, or their edges break up into dark dots
def tyre(image, lamps):
    small = quantized(image, TYRE_COLORS)
    if not lamps:
        return small
    own = quantized(lamps, LAMP_COLORS)
    mask = lamps.getchannel("A").point(lambda a: 255 if a else 0)
    return beside(small, TYRE_COLORS, own, own.getpalette("RGBA")[:4*LAMP_COLORS], (0, 0), mask)


# a tyre picture over a light: steps holds the light's strength at each pixel, drawn where the picture is clear
def glowing(small, steps, color, solid, count):
    first = len(small.getpalette("RGBA"))//4
    colors = [part for step in range(count) for part in (*color, step*solid//(count - 1))]
    clear = small.convert("RGBA").getchannel("A").point(lambda a: 0 if a else 255)
    mask = ImageChops.multiply(clear, steps.point(lambda step: 255 if step else 0))
    return beside(small.copy(), first, steps, colors, (0, 0), mask)


# the head beams fade over the empty page, where a common palette draws rings: each opacity gets a color
def lit_car(image, unlit):
    shade = image.getchannel("A").point(lambda a: round(a*(BEAM_SHADES - 1)/255))
    empty = unlit.getchannel("A").point(lambda a: 0 if a else 255)
    empty.paste(0, (image.width//2, 0, image.width, image.height))  # the tail lamps keep the common colors
    colors = []
    for level in range(BEAM_SHADES):
        where = ImageChops.multiply(empty, shade.point([255 if value == level else 0 for value in range(256)]))
        mean = ImageStat.Stat(image, where).mean if where.getbbox() else (0, 0, 0, 0)
        colors += [round(value) for value in mean]
    return beside(quantized(image, CAR_COLORS), CAR_COLORS, shade, colors, (0, 0), empty)
