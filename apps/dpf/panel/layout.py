# SPDX-License-Identifier: GPL-3.0-only
# the image database of the app's pages and the Classic positions of their models
import io
from pathlib import Path

from PIL import Image

from sport_panel import Panel as SportPanel
from scene import GLYPHS, monitor, statistics
from shapes import fewer_shades
from png_pack import smaller
import car_art
import honeycomb
import icons
import indexed
import injector_art as injectors
import labels
import motion_art as motion
import notice_art as notices
import pages_art as art
import parts
import spin_art
import tyre_art
import welcome_art

BASES = {"big": 55100, "monitor": 55130}
FACTORY_FLAG = 56892
# right of the filter's middle, so that two digits and the percent sign are centred under it
PERCENT_AT = tuple(at + offset for at, offset in zip(honeycomb.AT, honeycomb.PERCENT_AT))
# the big digits sit low in their three models, whose shared size reaches a wheel of the car from each
BIG_SIZE, BIG_AT = (582, 224), (21, 150)
BIG_END, BIG_LINE = 92, 60  # the large cells end here, beside the unit, on the baseline of 60 high ones
FIGURE_AT = (BIG_AT[0], BIG_AT[1] + BIG_LINE - GLYPHS["big"][1])
SOOT_PERCENT = (36, "big", 3, False, PERCENT_AT[0] - BIG_AT[0], PERCENT_AT[1] - BIG_AT[1])
# a model has one size, so that each picture of it is padded to the slot that holds all of them
HONEYCOMB_SLOT = (*honeycomb.AT, 730, 290)  # the filter's photo and soot load, and by the car's rear wheels
PICTURE_SLOT = (*art.SLOT, *art.SIZE)        # also by the car's front right wheel, pills and notices
MOVING_SLOT = (*art.MOVING_AT, 420, 356)     # also by the car's front left wheel
# the slot of the model at each wheel of the car
WHEEL_SLOTS = (MOVING_SLOT, PICTURE_SLOT, HONEYCOMB_SLOT, HONEYCOMB_SLOT)

def fitted(image, slot, at=None):
    x, y = at or slot[:2]
    canvas = Image.new("RGBA", slot[2:])
    canvas.alpha_composite(image, (x - slot[0], y - slot[1]))
    return canvas


# the slot of one of the three models of the big digits, the last digit's first
def big_slot(model):
    width = GLYPHS["big"][0]
    return (SOOT_PERCENT[4] + BIG_END - (model + 1)*width, SOOT_PERCENT[5] - BIG_LINE + 4, *BIG_SIZE)


def cropped(image, slot):
    x, y, w, h = slot
    return image.crop((x, y, x + w, y + h))


def within(box, slot):
    return box[0] - slot[0], box[1] - slot[1], box[2] - slot[0], box[3] - slot[1]


def png(image):
    stream = io.BytesIO()
    image.save(stream, "PNG", optimize=True)
    return stream.getvalue()


class Panel(SportPanel):
    # factory_flag keeps the head unit's own checkered flag on the toolbar button; the images are drawn for an
    # engine of four or six cylinders, which only the injection picture shows
    def __init__(self, factory_flag=False, cylinders=4):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.factory_flag = factory_flag
        self.cylinders = cylinders
        model = self.tree.find(".//imageIdModel[@id='30']")
        if factory_flag:
            model.set("imageId", str(FACTORY_FLAG))
            model.set("preinst", "true")

    def group(self, model, kind, count, fraction, left, baseline):
        width, size = GLYPHS[kind]
        base = BASES[kind]
        for i in range(count):
            self.place(model+i, base + 11, left + (count-1-i)*width, baseline-size+4)
        if fraction:
            self.place(model+count, base+22, left + count*width, baseline-size+4)

    def pad(self, base, images, slot, at=None):
        self.add(base, [fitted(image, slot, at) for image in images])

    # the slot's part of pictures drawn on a whole page
    def cut(self, base, images, slot):
        self.add(base, [cropped(image, slot) for image in images])

    def install(self):
        tabs = [tab(split)[0] for split in (False, True) for tab in (monitor, statistics)]
        self.add(55000, [fewer_shades(image, 24, 12) for image in tabs])
        self.pad(55010, [honeycomb.photo(), honeycomb.blank()], HONEYCOMB_SLOT)
        self.pad(55020, honeycomb.overlays(), HONEYCOMB_SLOT)
        self.pad(55040, [honeycomb.blank()], HONEYCOMB_SLOT)
        self.pad(55100, parts.digits(*GLYPHS["big"], stroke=2), (0, 0, *BIG_SIZE), FIGURE_AT)
        self.add(55130, parts.digits(*GLYPHS["monitor"]))
        if not self.factory_flag:
            self.add(55300, [icons.toolbar()])
        self.install_pages()
        self.install_extras()

    # what the engine, turbo, injection, battery and gearbox pages add
    def install_pages(self):
        self.add(55301, [icons.toolbar_engine(), icons.toolbar_turbo(), icons.toolbar_injector(),
                         icons.toolbar_battery()])
        self.add(55400, [art.backdrop(page, split) for page in art.PAGES for split in (False, True)])
        self.add(55410, [art.blank_picture(), *(art.picture(page, cylinders=self.cylinders) for page in art.PAGES)])
        self.pad(55420, art.charges(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55440, motion.soot(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55444, motion.burn(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55448, spin_art.spin("engine"), MOVING_SLOT, art.MOVING_AT)
        self.pad(55451, spin_art.spin("turbo"), MOVING_SLOT, art.MOVING_AT)
        self.add(55500, parts.points(*GLYPHS["monitor"]))
        self.add(55510, [parts.plus(*GLYPHS["monitor"])])
        self.add(55511, parts.wide_digits(*GLYPHS["monitor"]))
        self.pad(55530, parts.points(*GLYPHS["big"], stroke=2), (0, 0, *BIG_SIZE), FIGURE_AT)
        self.add(55600, parts.correction_marks())
        self.add(55610, parts.corrections())

    # the welcome page, the fault codes, the last buttons, the state of a regeneration and the notices
    def install_extras(self):
        self.add(55004, [welcome_art.backdrop(False), welcome_art.backdrop(True), welcome_art.split_backdrop(),
                         notices.faults_backdrop(False), notices.faults_backdrop(True)])
        self.add(55305, [icons.toolbar_welcome(), icons.toolbar_faults(), icons.toolbar_gearbox(),
                         icons.toolbar_clear()])
        self.install_car()
        self.add(55820, [notices.regeneration_pill(state) for state in ("off", "on", "blocked")])
        self.add(55830, notices.notices())

    # what opens on the car, and the pressure beside each wheel
    def install_car(self):
        for i, (image, wheel) in enumerate(zip(car_art.opened(), car_art.OPENED_BY)):
            self.cut(55800 + i, [image], WHEEL_SLOTS[wheel])
        # the tyres are on the models of the big digits, apart from the figures so that they take little space
        for model, pictures in enumerate(car_art.tyre_colours()):
            slot = big_slot(model)
            small = [indexed.tyre(cropped(image, slot), lamps and cropped(lamps, slot)) for image, lamps in pictures]
            self.add(56400 + 6*model, small)
            if model == 0:  # the same again with the cabin lit
                light = cropped(car_art.cabin_light(), slot)
                self.add(56421, [indexed.glowing(image, light, car_art.WARM, car_art.GLOW, car_art.STEPS)
                                 for image in small])
        for wheel, slot in enumerate(WHEEL_SLOTS):
            badge = car_art.badge_box() if wheel == 0 else None
            self.add(56000 + 100*wheel, [indexed.pressure(cropped(image, slot), badge and within(badge, slot))
                                         for image in tyre_art.pictures(wheel)])

    def generate(self, target):
        self.install()
        # the description installs the welcome page without any value: a dash beside each wheel
        self.place(32, 55004, 0, 0)
        self.place(34, 56300, *HONEYCOMB_SLOT[:2])
        self.place(35, 56200, *HONEYCOMB_SLOT[:2])
        # the other pages' picture, and what moves on every page, lie under the centre value
        self.place(59, 56100, *PICTURE_SLOT[:2])
        self.place(60, 56000, *MOVING_SLOT[:2])
        for i in range(3):  # the big digits start as tyres without a colour
            self.place(SOOT_PERCENT[0] + i, 56400 + 6*i, *big_slot(i)[:2])
        for group in monitor(False)[1]:
            self.group(*group)
        for model, x in enumerate(injectors.BOXES, 61):
            self.place(model, 55601, x - parts.CORRECTION[0]//2, 253)
        self.beside_split_screen()
        labels.add(self.tree)
        return self.save(target)

    def indexed(self, index, large):
        if index == 55005:
            return indexed.lit_car(self.images[55005], self.images[55004])
        colors = indexed.CAR_COLORS if index == 55004 else indexed.LARGE_COLORS if large else indexed.SMALL_COLORS
        return indexed.quantized(self.images[index], colors)

    def save(self, target):
        for index, data in super().save(target):
            if len(data) > 500 and self.images[index].mode != "P":  # a tiny one gains nothing
                data = min(data, png(self.indexed(index, len(data) > 6000)), key=len)
            yield index, smaller(data)

    # the photo and the percentage have no room there, the two columns of cards get narrower
    def beside_split_screen(self):
        self.split = True
        self.place(33, 55006, 0, 0)
        for (model, _, count, fraction, x, _), (_, _, _, _, narrow, _) in zip(monitor(False)[1], monitor(True)[1]):
            self.move(range(model, model + count + fraction), narrow - x, 0)
