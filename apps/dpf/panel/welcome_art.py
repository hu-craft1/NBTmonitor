# SPDX-License-Identifier: GPL-3.0-only
# the backdrops of the welcome page: how the app is used, who made it and where to find the maker
from math import cos, radians, sin

from PIL import Image, ImageDraw

from draw import font, GRAY, WHITE
from parts import AMBER
from shapes import Pen, fewer_shades
import car_art
import icons
import words

HEADLINE = "Live diagnostics for your BMW diesel"
STEPS = (("Pick a page with the buttons", "on the left."), ("On DPF, press its button again", "for Statistics."),
         ("Values need a few seconds.", "A dash means no value."),
         ("Clearing fault codes: press", "the button again, then confirm."))
PAGES = ("DPF", "Engine", "Turbo", "Injection", "Battery", "Gearbox", "Faults")
LINK = "www.tiktok.com/@hucraftro"
NOTICE = "For personal use. Not for sale."
TEXT, LINE = "#dfe4ea", (96, 106, 120, 200)
# the room of a step's lines: beside the car they end before the pressures of its front wheels
BESIDE_CAR, ALONE = 248, 330


# translated words that have a room shrink to it
def write(image, x, baseline, text, size, color=WHITE, weight="Medium", anchor="ls", room=None):
    if room:
        text = words.of(text)
        size = words.fit(text, size, room, weight)
    ImageDraw.Draw(image).text((x, baseline), text, color, font=font(size, weight), anchor=anchor)


# a car without its particulate filter has no page for it, so no step and no mark of it
def how_to(image, room, fitted=True):
    write(image, 20, 34, HEADLINE, 30, WHITE, "Bold", room=420)
    write(image, 20, 76, "How to use", 26, AMBER, "Bold", room=250)
    for n, lines in enumerate(STEPS if fitted else STEPS[:1] + STEPS[2:]):
        top = 87 + 52*n
        dot = Pen(24, 24, "#e2282e")
        dot.dot(12, 12, 11)
        dot.draw.text((48, 50), str(n + 1), WHITE, font=font(60, "Bold"), anchor="mm")
        image.alpha_composite(dot.result(), (20, top + 10))
        write(image, 54, top + 19, lines[0], 22, TEXT, room=room)
        write(image, 54, top + 42, lines[1], 22, TEXT, room=room)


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
    write(image, 96, 329, "Powered by", 22, GRAY, room=120)
    write(image, 96, 366, "HUCraft", 37, WHITE, "Bold")
    right = min(1006, image.width - 18)
    write(image, right, 347, LINK, 23, WHITE, "Bold", "rs")
    write(image, right, 370, NOTICE, 20, TEXT, anchor="rs", room=320)


def page_marks(image, fitted=True):
    drawn = (icons.toolbar(), icons.toolbar_engine(), icons.toolbar_turbo(), icons.toolbar_injector(),
             icons.toolbar_battery(), icons.toolbar_gearbox(), icons.toolbar_faults())
    marks = list(zip(PAGES, drawn))[0 if fitted else 1:]
    for i, (name, icon) in enumerate(marks):
        middle = 290 + 33*(len(PAGES) - len(marks)) + 66*i  # fewer marks stay centred
        image.alpha_composite(icon.resize((44, 34), Image.Resampling.LANCZOS), (middle - 22, 306))
        write(image, middle, 367, name, 17, "#c3cad3", "Medium", "ms", room=63)


# the closed car without its near doors and bonnet lines, its lamps lit when the real ones are on; the doors, the
# bonnet, what opens and the pressures lie above it
def backdrop(lights, fitted=True):
    image = car_art.layer("body-lit" if lights else "body")
    how_to(image, BESIDE_CAR, fitted)
    signature(image)
    page_marks(image, fitted)
    return fewer_shades(image, 12, 8)


def split_backdrop(fitted=True):
    image = Image.new("RGBA", (690, 374))
    how_to(image, ALONE, fitted)
    signature(image)
    return fewer_shades(image, 20, 10)
