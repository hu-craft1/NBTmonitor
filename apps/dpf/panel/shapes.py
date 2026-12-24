# SPDX-License-Identifier: GPL-3.0-only
# smooth line art: shapes are drawn four times larger and shrunk, so their edges are not stair steps
from PIL import Image, ImageDraw

from draw import WHITE

K = 4


class Pen:
    def __init__(self, width, height=None, color=WHITE, thickness=1.7):
        self.size = width, height or width
        self.color, self.thickness = color, thickness
        self.image = Image.new("RGBA", (self.size[0]*K, self.size[1]*K))
        self.draw = ImageDraw.Draw(self.image)

    def scaled(self, points):
        return [(x*K, y*K) for x, y in points]

    def dot(self, x, y, radius, fill=True):
        box = self.scaled([(x-radius, y-radius), (x+radius, y+radius)])
        if fill:
            self.draw.ellipse(box, self.color)
        else:
            self.draw.ellipse(box, None, self.color, round(self.thickness*K))

    def line(self, *points):
        self.draw.line(self.scaled(points), self.color, round(self.thickness*K), joint="curve")
        for x, y in (points[0], points[-1]):
            self.dot(x, y, self.thickness/2)

    def outline(self, *points):
        self.line(*points, points[0])

    def circle(self, x, y, radius):
        self.dot(x, y, radius, False)

    def arc(self, x, y, radius, start, end):
        box = self.scaled([(x-radius, y-radius), (x+radius, y+radius)])
        self.draw.arc(box, start, end, self.color, round(self.thickness*K))

    def rounded(self, box, radius):
        (x0, y0), (x1, y1) = box
        self.draw.rounded_rectangle(self.scaled([(x0, y0), (x1, y1)]), radius*K, None, self.color,
                                    round(self.thickness*K))

    def result(self):
        return self.image.resize(self.size, Image.Resampling.LANCZOS)


def outlined(width, height, radius, color, thickness=1.4):
    pen = Pen(width, height, color, thickness)
    inset = thickness / 2
    pen.rounded(((inset, inset), (width-inset, height-inset)), radius)
    return pen.result()


# a vertical gradient from the top color to the bottom color
def gradient(width, height, top, bottom):
    image = Image.new("RGBA", (width, height))
    draw = ImageDraw.Draw(image)
    for y in range(height):
        mix = y / max(1, height-1)
        draw.line([(0, y), (width, y)], tuple(round(a + (b-a)*mix) for a, b in zip(top, bottom)) + (255,))
    return image


# fewer shades compress far better and look the same on the screen
def fewer_shades(image, step=12, shade=6):
    alpha = image.getchannel("A").point(lambda a: 255 if a > 248 - step//2 else 0 if a < 12 else
                                        a//step*step + step//2)
    colors = image.convert("RGB").point(lambda c: min(255, c//shade*shade + shade//2))
    colors.putalpha(alpha)
    colors.paste((0, 0, 0, 0), mask=alpha.point(lambda a: 255 if a == 0 else 0))
    return colors
