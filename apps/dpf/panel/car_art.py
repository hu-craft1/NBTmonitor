# SPDX-License-Identifier: GPL-3.0-only
# the car of the welcome page seen from above: the closed car, what opens on it and its lamps
from math import hypot, pi, sin
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter


HERE = Path(__file__).resolve().parent / "renders"
PAGE = (1024, 374)
# left, top, width and height of the renders on the page
CANVAS = (448, 2, 542, 298)
# the wheels front left, front right, rear left and rear right
HUBS = ((547, 245), (542, 81), (873, 243), (854, 82))
# each head lamp and where its beam ends, the near side first, mirrored about the car's middle
BEAMS = (((457, 200), (291, 236)), ((457, 100), (291, 64)))
# each lamp as a curve inside its corner of the car: its start, two handles and its end, the near side first
FRONTS = (((453, 186), (456, 208), (472, 221), (499, 227)), ((456, 112), (458, 92), (473, 76), (499, 71)))
TAILS = (((981, 167), (981, 193), (967, 210), (940, 217)), ((972, 109), (971, 79), (955, 62), (925, 56)))
# the seats the interior light falls on
CABIN = (656, 78, 876, 216)
# the warm colour of the cabin's light, how solid its brightest step is, and the steps from none to that
WARM, GLOW, STEPS = (255, 208, 120), 248, 24
# the lamps are drawn this many times larger and scaled down, so that their curves stay smooth
SMOOTH = 4


def layer(name):
    image = Image.new("RGBA", PAGE)
    render = Image.open(HERE / f"{name}.png").convert("RGBA")
    image.alpha_composite(render.resize(CANVAS[2:], Image.Resampling.LANCZOS), CANVAS[:2])
    return image


# light from start to end, widening from near to far and fading as it goes
def beam(start, end, near, far, color, strength, blur):
    shade = Image.new("L", PAGE)
    draw = ImageDraw.Draw(shade)
    (x0, y0), (x1, y1) = start, end
    length = hypot(x1 - x0, y1 - y0)
    across = ((y0 - y1)/length, (x1 - x0)/length)
    for step in range(40):
        corners = []
        for part, side in ((step, 1), (step + 1, 1), (step + 1, -1), (step, -1)):
            t = part/40
            half = side*(near + (far - near)*t)
            corners.append((x0 + (x1 - x0)*t + across[0]*half, y0 + (y1 - y0)*t + across[1]*half))
        draw.polygon(corners, fill=round(strength*(1 - step/40)**0.9))
    light = Image.new("RGBA", PAGE, color)
    light.putalpha(shade.filter(ImageFilter.GaussianBlur(blur)))
    return light


# the two beams, a whole page to lie under the car
def head_lamps():
    image = Image.new("RGBA", PAGE)
    for start, end in BEAMS:
        image.alpha_composite(beam(start, end, 7, 38, (190, 220, 255), 165, 8))
        image.alpha_composite(beam(start, end, 3, 13, (240, 248, 255), 235, 4))
    return image


# the cabin's light on a whole page, each pixel the step of its strength: soft, with no spot in it
def cabin_light():
    shape = Image.new("L", PAGE)
    ImageDraw.Draw(shape).ellipse(CABIN, fill=172)
    light = shape.filter(ImageFilter.GaussianBlur(20))
    return light.point(lambda a: round(min(a, GLOW)*(STEPS - 1)/GLOW))


# the tail lamps of a car with its lights off: the same shapes, as glass
def unlit_lamps(image):
    for points in TAILS:
        lamp_at(image, points, (120, 155, 210, 60), (185, 212, 250, 165))


# the lamps of a car with its lights on, over its drawing
def lamps(image):
    for corners in FRONTS:
        lamp_at(image, corners, (240, 248, 255, 250), (255, 255, 255, 255))
    for corners in TAILS:
        lamp_at(image, corners, (255, 40, 30, 245), (255, 160, 140, 255))


def along(points, t):
    a, b, c, d = points
    u = 1 - t
    return tuple(u*u*u*a[i] + 3*u*u*t*b[i] + 3*u*t*t*c[i] + t*t*t*d[i] for i in (0, 1))


# a lamp lit along its curve, widest in the middle and round at both ends, with nothing thrown around it
def lamp_at(image, points, color, edge):
    left, top = (min(p[i] for p in points) - 6 for i in (0, 1))
    size = tuple(max(p[i] for p in points) + 6 - start for i, start in ((0, left), (1, top)))
    lamp = Image.new("RGBA", (size[0]*SMOOTH, size[1]*SMOOTH), edge[:3] + (0,))
    draw = ImageDraw.Draw(lamp)
    for shade, thinner in ((edge, 0), (color, 0.9)):
        for step in range(121):
            x, y = along(points, step/120)
            x, y, radius = x - left, y - top, 1.5 + 2.3*sin(pi*step/120) - thinner
            draw.ellipse([v*SMOOTH for v in (x - radius, y - radius, x + radius, y + radius)], fill=shade)
    image.alpha_composite(lamp.resize(size, Image.Resampling.LANCZOS), (left, top))


# the indicators of one side, at the nose and at the tail: 0 the left, which is the near side, 1 the right
def indicators(image, side):
    for corners in (FRONTS[side], TAILS[side]):
        lamp_at(image, corners, (255, 166, 0, 250), (255, 222, 140, 255))
    return image


def with_badge(image):
    image.alpha_composite(layer("car-badge"))
    return image


# the part of the page the badge is drawn in
def badge_box():
    return layer("car-badge").getbbox()


# a wheel's tyre alone on a page, green or red as the car's own status screen paints it
def tyre(wheel, wrong):
    x, y = HUBS[wheel]
    box = (x - 46, y - 46, x + 46, y + 40)
    image = Image.new("RGBA", PAGE)
    image.alpha_composite(layer("car-tyres-low" if wrong else "car-tyres-ok").crop(box), box[:2])
    return image


# the pictures of the tyres and indicators, each with its lit lamps alone or none, a tyre's state being 0 for no
# colour, 1 green and 2 red: the rear left wheel with the left indicators off and lit, the rear right one with
# the right ones, then both front wheels
def tyre_colours():
    def lit(wheel, state):
        return tyre(wheel, state == 2) if state else Image.new("RGBA", PAGE)

    for side, wheel in enumerate((2, 3)):
        lamps = indicators(Image.new("RGBA", PAGE), side)
        yield [(indicators(lit(wheel, state), side), lamps) if on else (lit(wheel, state), None)
               for on in (False, True) for state in range(3)]
    front = []
    for left in range(3):
        for right in range(3):
            image = lit(0, left)
            image.alpha_composite(lit(1, right))
            front.append((image, None))
    yield front


# what opens, each a whole page with nothing else on it: the pictures of each wheel's model
def opened():
    door0, door2 = layer("car-door0"), layer("car-door2")
    hood, boot = layer("car-hood"), layer("car-boot")
    both = hood.copy()
    both.alpha_composite(door0)
    boot_door = boot.copy()
    boot_door.alpha_composite(door2)
    nothing = Image.new("RGBA", PAGE)
    return (with_badge(Image.new("RGBA", PAGE)), with_badge(door0.copy()), hood, both, layer("car-door1"), nothing,
            door2, boot, boot_door, layer("car-door3"), nothing)


# the wheel whose model shows each of them
OPENED_BY = (0, 0, 0, 0, 1, 1, 2, 2, 2, 3, 3)
