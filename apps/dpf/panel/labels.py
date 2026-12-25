# SPDX-License-Identifier: GPL-3.0-only
# the text components: the fault table and the count under it, the gearbox's figures and the statistics
import xml.etree.ElementTree as ET

import split_screen

import gearbox_art as gearbox
import scene

HEIGHT, INSET = 42, 16  # a Classic label and the space it leaves left of its text
ROWS = (48, 100, 152, 204)
# the first model of each column of the fault table, where it starts on the page and its width
COLUMNS = ((200, 40, 810), (204, 860, 150))
STATISTICS_WIDTH = 344  # what the split screen has right of the row names


# model, place on the screen as left, top and width, and the left in split screen, where the fault table is hidden
def places():
    for first, x, width in COLUMNS:
        for row, top in enumerate(ROWS):
            yield first + row, (x + 4 - INSET, top + 8 + 1, width), split_screen.HIDDEN
    yield 208, (40 + 4 - INSET, 263, 900), split_screen.HIDDEN  # under the last row
    for model, (x, split_x, top) in enumerate(gearbox.figures(), 209):
        yield model, (x + 4 - INSET, top + 8, gearbox.ROOM + INSET), split_x + 4 - INSET
    full, split = scene.VALUES_AT
    for row in range(len(scene.ROWS)):
        top = scene.ROW_TOP + scene.ROW_STEP*row
        yield 219 + row, (full + 4 - INSET, top + 8, STATISTICS_WIDTH), split + 4 - INSET


def add(tree):
    models, items = tree.find(".//models"), tree.find(".//components")
    for model, (x, y, width), split_x in places():
        ET.SubElement(models, "raDataModel", id=str(model))
        widget = ET.SubElement(items, "label", id=str(model + 100), model=str(model), text=" ")
        props = ET.SubElement(widget, "properties")
        for key, value in ((1, "true"), (2, "false"), (3, "true"), (39, 0), (9, width), (10, HEIGHT)):
            ET.SubElement(props, "property", id=str(key), value=str(value))
        split_screen.position(props, 20, x, split_x)
        ET.SubElement(props, "property", id="21", value=str(y))
