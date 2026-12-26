# SPDX-License-Identifier: GPL-3.0-only
# verify the generated layout, its toolbar buttons, every installed image and the blank state
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parent)]
from idrive_page import build_images, check_description
from layout import Panel
from layout_check import check_places
from test_extras import EXTRAS, check_buttons, check_extras
import honeycomb
import pages_art
import preview

SLOTS = range(32, 67)
PNGS = {}
IMAGES = [*range(55000, 55004), 55010, 55011, *range(55020, 55031), 55040, *range(55100, 55123),
          *range(55130, 55153), 55300, *range(55301, 55305),
          *range(55400, 55410), *range(55410, 55416), *range(55420, 55431), *range(55440, 55454), *range(55500, 55521),
          *range(55530, 55540), *range(55600, 55604), *range(55610, 55771)]
IMAGES = sorted(IMAGES + EXTRAS)


def check_settings(tree):
    # OPTION > Animations: a radio button for on and one for off, on a state of the page's
    assert [b.get("action") for b in tree.findall(".//toolbarHmiState/optionComponents/button")] == ["901"]
    assert tree.find(".//hmiAction[@id='901']").get("target") == "903"
    state = tree.find(".//hmiState[@id='903']")
    radios = state.findall("components/radiobutton")
    assert [(r.get("action"), r.get("model"), r.get("text")) for r in radios] == \
        [("908", "911", "On"), ("909", "912", "Off")]
    assert state.get("parentId") == "10" and tree.find(".//focusEvent[@target='903']") is not None


# the images for six cylinders have the same names, and differ in the injection picture alone
def check_six(folder):
    target = folder / "six"
    target.mkdir()
    build_images(target / "Dpf_ALL_Images.zip", Panel(False, 6).generate(target / "Dpf.xml"))
    assert (target / "Dpf.xml").read_bytes() == (folder / "Dpf.xml").read_bytes()
    with ZipFile(folder / "Dpf_ALL_Images.zip") as four, ZipFile(target / "Dpf_ALL_Images.zip") as six:
        assert sorted(four.namelist()) == sorted(six.namelist())
        assert [n for n in four.namelist() if four.read(n) != six.read(n)] == ["55413.png"]


def check_layout(tree, images, flag):
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    check_buttons(tree, models, flag)
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [len(SLOTS)]
    assert len(states[0].findall("components/*")) <= 60  # iDrive draws no more
    assert states[0].get("textModel") == "4" and tree.find(".//raDataModel[@id='4']") is not None
    assert set(models) == set(SLOTS)
    check_settings(tree)
    beside = check_places(tree, models, images)
    # the picture, the centre value and the corrections have no room beside the split screen
    assert beside == {33, *range(39, 59)}, sorted(beside)
    return models


# every glyph set and overlay is complete and shows something where it should
def check_images(images):
    assert sorted(images) == IMAGES
    for base in (55100, 55130):
        assert all(images[base+i].getbbox() for i in range(11)) and not images[base+11].getbbox()
        assert all(images[base+i].getbbox() for i in range(12, 22)) and not images[base+22].getbbox()
    assert images[55010].size == images[55011].size == images[55040].size == images[55020].size
    assert not images[55011].getbbox() and not images[55040].getbbox() and images[55010].getbbox()
    areas = [images[55020+i].getchannel("A").point(lambda a: 255 if a > 60 else 0).histogram()[255] for i in range(11)]
    assert areas == sorted(areas) and areas[10] > 1.5 * areas[0], areas
    assert images[55000].size == images[55001].size == (1024, 374) and images[55002].size == (690, 374)
    for name in range(55000, 55004):  # outlines and text only, no panel fill
        assert images[name].getchannel("A").histogram()[0] > 0.75 * images[name].width * 374
    assert all(images[i].size == (52, 40) for i in range(55300, 55305))
    check_pages(images)
    check_moving(images)
    check_extras(images)
    assert max(len(png) for png in PNGS.values()) <= 262144  # the most one image may hold


# the engine, turbo, injection, battery and gearbox pages: backdrops, pictures, window, glyphs and corrections
def check_pages(images):
    assert all(images[i].size == ((1024, 374) if i % 2 == 0 else (690, 374)) for i in range(55400, 55410))
    assert not images[55410].getbbox() and all(images[i].getbbox() for i in range(55411, 55416))
    assert len({images[i].size for i in range(55410, 55416)}) == 1
    assert not images[55420].getbbox() and all(images[i].getbbox() for i in range(55421, 55431))
    assert all(images[i].size == images[55130].size for i in range(55500, 55511))
    assert all(images[i].size == images[55142].size for i in range(55511, 55521))
    assert all(images[i].size == images[55100].size for i in range(55530, 55540))
    assert not images[55601].getbbox() and all(images[i].getbbox() for i in (55600, 55602, 55603))
    assert all(images[i].getbbox() and images[i].size == images[55601].size for i in range(55610, 55771))


# the moving layer: one size for all, so that its one component shows any of them
def check_moving(images):
    moving = [*range(55420, 55431), *range(55440, 55454)]
    assert len({images[i].size for i in moving}) == 1
    assert all(images[i].getbbox() for i in moving[1:])
    for frames in ((55440, 4), (55444, 4), (55448, 3), (55451, 3)):
        shots = [images[frames[0] + i].tobytes() for i in range(frames[1])]
        assert len(set(shots)) == len(shots), frames  # every beat looks different from the others


# the centre value of a page has free room on its picture, and its unit right beside it
def check_centre(images):
    left, baseline = (at + offset for at, offset in zip(honeycomb.AT, honeycomb.PERCENT_AT))
    for name in (55411, 55412, 55414):  # engine, turbo, battery
        alpha = images[name].getchannel("A")
        x, y = left - pages_art.SLOT[0], baseline - pages_art.SLOT[1]
        assert not alpha.crop((x, y - 40, x + 96, y)).point(lambda a: 255 if a > 40 else 0).getbbox(), name
        assert alpha.crop((x + 100, y - 30, x + 140, y)).point(lambda a: 255 if a > 200 else 0).getbbox(), name


# the installed starting images are the ones the page code picks for a tab with no readings
def check_blank(panel, models, folder):
    chosen = preview.models(preview.dump_tool(folder), folder, "blank")
    for model, image in models.items():
        assert chosen[model] == image, (model, chosen[model], image)


def main():
    for flag in (False, True):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            panel = Panel(flag)
            frames = list(panel.generate(folder / "Dpf.xml"))
            archive = folder / "Dpf_ALL_Images.zip"
            build_images(archive, frames)
            assert archive.stat().st_size < 900000
            with ZipFile(archive) as db:
                assert db.testzip() is None
                PNGS.clear()
                PNGS.update({int(Path(n).stem): db.read(n) for n in db.namelist()})
                images = {i: Image.open(io.BytesIO(png)).convert("RGBA") for i, png in PNGS.items()}
            assert sorted(images) == [i for i in IMAGES if not (flag and i == 55300)]
            if not flag:
                check_images(images)
                check_centre(images)
            models = check_layout(ET.parse(folder / "Dpf.xml"), images, flag)
            check_blank(panel, models, folder)
            check_description(folder / "Dpf.xml")
            if not flag:
                check_six(folder)
    print(len(IMAGES), "installed images and", len(SLOTS), "models verified")


if __name__ == "__main__":
    main()
