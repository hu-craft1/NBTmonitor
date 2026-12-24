# SPDX-License-Identifier: GPL-3.0-only
# the backdrops of the welcome page: how the app is used, who made it and where to find the maker
from math import cos, radians, sin

from PIL import Image, ImageDraw

from draw import font, GRAY, WHITE
from parts import AMBER
from shapes import Pen, fewer_shades
import car_art
import icons

HEADLINE = "Live diagnostics for your BMW diesel"
STEPS = (("Pick a page with the buttons", "on the left."), ("On DPF, press its button again", "for Statistics."),
         ("Values need a few seconds.", "A dash means no value."),
         ("Clearing fault codes: press", "the button again, then confirm."))
PAGES = ("DPF", "Engine", "Turbo", "Injection", "Battery", "Gearbox", "Faults")
LINK = "www.tiktok.com/@hucraftro"
TEXT, LINE = "#dfe4ea", (96, 106, 120, 200)


def write(image, x, baseline, words, size, color=WHITE, weight="Medium", anchor="ls"):
    ImageDraw.Draw(image).text((x, baseline), words, color, font=font(size, weight), anchor=anchor)


def how_to(image):
    write(image, 20, 34, HEADLINE, 30, WHITE, "Bold")
    write(image, 20, 76, "How to use", 26, AMBER, "Bold")
    for n, lines in enumerate(STEPS):
        top = 87 + 52*n
        dot = Pen(24, 24, "#e2282e")
        dot.dot(12, 12, 11)
        dot.draw.text((48, 50), str(n + 1), WHITE, font=font(60, "Bold"), anchor="mm")
        image.alpha_composite(dot.result(), (20, top + 10))
        write(image, 54, top + 19, lines[0], 22, TEXT)
        write(image, 54, top + 42, lines[1], 22, TEXT)


def hexagon(middle, radius):
    return [(middle + radius*cos(radians(a)), middle + radius*sin(radians(a))) for a in range(-90, 270, 60)]


def logo(size=66):
    scale = size/68
    pen = Pen(size, size, "#d7dde5", 2.6*scale)
    pen.draw.polygon(pen.scaled(hexagon(34*scale, 33*scale)), (22, 27, 38, 255))
    pen.outline(*hexagon(34*scale, 32*scale))
    pen.draw.text((136*scale, 124*scale), "HU", WHITE, font=font(round(136*scale), "Bold"), anchor="mm")
    under = ((21, 47), (49, 47), (45, 52), (17, 52))
    pen.draw.polygon(pen.scaled([(x*scale, y*scale) for x, y in under]), (226, 40, 46, 255))
    return pen.result()


def signature(image):
    ImageDraw.Draw(image).line([(18, 302), (image.width - 18, 302)], LINE, 1)
    image.alpha_composite(logo(), (18, 307))
    write(image, 96, 329, "Powered by", 22, GRAY)
    write(image, 96, 366, "HUCraft", 37, WHITE, "Bold")
    write(image, min(1006, image.width - 18), 350, LINK, 23, WHITE, "Bold", "rs")


def page_marks(image):
    drawn = (icons.toolbar(), icons.toolbar_engine(), icons.toolbar_turbo(), icons.toolbar_injector(),
             icons.toolbar_battery(), icons.toolbar_gearbox(), icons.toolbar_faults())
    for i, (name, icon) in enumerate(zip(PAGES, drawn)):
        middle = 290 + 66*i
        image.alpha_composite(icon.resize((44, 34), Image.Resampling.LANCZOS), (middle - 22, 306))
        write(image, middle, 367, name, 17, "#c3cad3", "Medium", "ms")


# the closed car, with its lamps lit when the real ones are on; what opens and the pressures lie above it.
# the beams keep finer shades than the rest, so that they fade without rings
def backdrop(lights):
    image = car_art.layer("car")
    car_art.unlit_lamps(image)
    how_to(image)
    signature(image)
    page_marks(image)
    image = fewer_shades(image, 20, 10)
    if lights:
        lit = fewer_shades(car_art.head_lamps(), 8, 12)
        lit.alpha_composite(image)
        car_art.lamps(lit)
        image = lit
    return image


def split_backdrop():
    image = Image.new("RGBA", (690, 374))
    how_to(image)
    signature(image)
    return fewer_shades(image, 20, 10)
