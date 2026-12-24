# SPDX-License-Identifier: GPL-3.0-only
# the digit sets and cylinder corrections installed for the pages
from PIL import Image, ImageDraw

from draw import font, GRAY, LIGHT, RED, WHITE

OUTLINE = "#05080d"
AMBER = "#ffb02e"
CAPTION = "#aab2bd"
def draw_text(image, x, baseline, text, size, color, stroke=0):
    ImageDraw.Draw(image).text((x, baseline), text, color, font=font(size, "Bold"), anchor="ls",
                               stroke_width=stroke, stroke_fill=OUTLINE)


# the unit right after a value in large digits, and the value's name after the unit
def after_value(image, at, unit, size, name):
    x, baseline = at
    draw_text(image, x, baseline, unit, size, WHITE, 2)
    after = x + font(size, "Bold").getlength(unit) + 10
    ImageDraw.Draw(image).text((after, baseline), name, CAPTION, font=font(22), anchor="ls")


# digits 0 to 9, a dash and a blank, then ".0" to ".9" and a blank tenth
def digits(width, size, color=WHITE, stroke=0):
    face = font(size, "Bold")
    for char in "0123456789\u2212 ":
        image = Image.new("RGBA", (width, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, color, font=face, anchor="ms",
                                   stroke_width=stroke, stroke_fill=OUTLINE)
        yield image
    for char in "0123456789 ":
        image = Image.new("RGBA", (width + size//4, size))
        if char != " ":
            draw_text(image, stroke, size-4, "." + char, size, color, stroke)
        yield image


# "0." to "9.": a digit with its point in one cell, squeezed where the two are wider than it
def points(width, size, stroke=0):
    face = font(size, "Bold")
    for char in "0123456789":
        needed = max(width, round(face.getlength(char + ".")) + 2*stroke)
        image = Image.new("RGBA", (needed, size))
        ImageDraw.Draw(image).text((needed//2, size-4), char + ".", WHITE, font=face, anchor="ms",
                                   stroke_width=stroke, stroke_fill=OUTLINE)
        yield image.resize((width, size), Image.Resampling.LANCZOS)


def plus(width, size):
    image = Image.new("RGBA", (width, size))
    ImageDraw.Draw(image).text((width//2, size-4), "+", WHITE, font=font(size, "Bold"), anchor="ms")
    return image


# the digits in the wider cell of a decimal card, at the same place as in the other cells
def wide_digits(width, size):
    for char in "0123456789":
        image = Image.new("RGBA", (width + size//4, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, WHITE, font=font(size, "Bold"), anchor="ms")
        yield image


CORRECTION = (76, 34)
GREEN = "#4cd27a"


# one colour with eight shades of edge: there are many of these images, and each stays small
def correction_image(text, color):
    edges = Image.new("L", CORRECTION)
    ImageDraw.Draw(edges).text((CORRECTION[0]//2, 25), text, 255, font=font(26, "Bold"), anchor="ms")
    image = Image.new("RGBA", CORRECTION, color)
    image.putalpha(edges.point(lambda a: (a + 16)//36*36))
    image.paste((0, 0, 0, 0), mask=image.getchannel("A").point(lambda a: 255 if a == 0 else 0))
    return image


# unknown, blank, below and above the range
def correction_marks():
    for text, color in (("\u2212\u2212", GRAY), ("", WHITE), ("<\u22124", AMBER), (">+4", AMBER)):
        yield correction_image(text, color)


# -4.00 to +4.00 milligrams in steps of 0.05, amber beyond 2.5
def corrections():
    for hundredths in range(-400, 401, 5):
        text = f"{hundredths/100:+.2f}".replace("-", "\u2212") if hundredths else "0.00"
        yield correction_image(text, GREEN if abs(hundredths) <= 250 else AMBER)
