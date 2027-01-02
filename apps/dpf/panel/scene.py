# SPDX-License-Identifier: GPL-3.0-only
# the backdrops of the filter's Monitor and Statistics tabs, in full and in split screen, and where their digits go
from PIL import Image

from draw import font, label, GRAY, WHITE
from shapes import gradient, outlined
import icons
import words

LINE = "#6b7480"
CAPTION = "#aab2bd"
GLYPHS = {"big": (28, 52), "monitor": (22, 42)}  # cell width and height of each digit set


# cells and baked text of one baseline, laid out from left to right
class Flow:
    def __init__(self, image, x, baseline, kind, size=26):
        self.image, self.x, self.baseline = image, x, baseline
        self.kind, self.size = kind, size
        self.groups = []

    def text(self, text, pad=7, color=WHITE):
        self.x += pad
        label(self.image, text, self.x, self.baseline, self.size, 0, color)
        self.x += font(self.size).getlength(text)

    def digits(self, model, count, fraction=False, pad=0):
        width, height = GLYPHS[self.kind]
        self.x += pad
        self.groups.append((model, self.kind, count, fraction, round(self.x), self.baseline))
        self.x += count*width + (width + height//4 if fraction else 0)


def tabs(image, active, boxes, names=("Monitor", "Statistics")):
    for index, (name, (left, right)) in enumerate(zip(names, boxes)):
        top, height = 334, 40
        if index == active:
            image.alpha_composite(gradient(right-left, height, (222, 32, 40), (126, 14, 18)), (left, top))
            image.alpha_composite(outlined(right-left, height, 2, "#e5575d", 1.2), (left, top))
            image.alpha_composite(Image.new("RGBA", (3, height), "#f2a33a"), (left, top))
        shown = words.of(name)
        label(image, shown, left + 14, top + 30, words.fit(shown, 32, right - left - 20), 0, WHITE)


CARDS = (
    ("Soot", icons.soot, 39, 2, True, "g"), ("Ash", icons.ash, 42, 2, True, "g"),
    ("Since regeneration", icons.road, 45, 4, False, "km"),
    ("Temperature before DPF", icons.thermometer, 49, 3, False, "\u00b0C"),
    ("Pressure difference", icons.gauge, 52, 3, False, "mbar"),
    ("Regeneration every", icons.regeneration, 55, 4, False, "km"),
)


# the six cards of a Monitor tab with the picture between the two columns of a full screen
def monitor(split, cards=CARDS, names=("Monitor", "Statistics")):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    columns = (18, 352) if split else (18, 746)
    width = 320 if split else 260
    groups = []
    for index, (name, icon, model, count, fraction, unit) in enumerate(cards):
        left, top = columns[index // 3], 16 + 84*(index % 3)
        image.alpha_composite(outlined(width, 74, 11, LINE), (left, top))
        image.alpha_composite(icon(), (left + 14, top + 18))
        shown = words.of(name)
        label(image, shown, left + 64, top + 24, words.fit(shown, 21, width - 70), 0, CAPTION)
        flow = Flow(image, left + 64, top + 64, "monitor")
        flow.digits(model, count, fraction)
        flow.text(unit)
        groups += flow.groups
    tabs(image, 0, ((30, 330), (360, 660)) if split else ((100, 460), (490, 850)), names)
    return image, groups, []


# the names of the rows; their figures are texts, from VALUES_AT on
ROWS = ("Regenerations", "Interrupted", "Time and fuel since regen.", "Soot measured / model",
        "ECU wants regen. / locked", "Exhaust sensors \u00b0C / link")
ROW_TOP, ROW_STEP = 8, 48
VALUES_AT = (520, 336)  # where the figures start, in full and in split screen


def statistics(split):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    for index, name in enumerate(ROWS):
        top = ROW_TOP + ROW_STEP*index
        image.alpha_composite(outlined(654 if split else 988, 40, 9, LINE), (18, top))
        shown = words.of(name)
        size = words.fit(shown, 29, VALUES_AT[split] - 40)
        label(image, shown, 32, top + 30, size, 0, WHITE)
    tabs(image, 1, ((30, 330), (360, 660)) if split else ((100, 460), (490, 850)))
    return image, [], []
