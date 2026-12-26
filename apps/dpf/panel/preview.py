# SPDX-License-Identifier: GPL-3.0-only
# composes the installed images of each page the way the head unit would, from the models the page code picks
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parent)]
from draw import font
from layout import Panel
import labels

BACKGROUND = (9, 13, 20, 255)


def dump_tool(folder):
    binary = folder / "dump_models"
    source = ROOT / "apps/dpf/page/dump_models_host.cpp"
    subprocess.run(["g++", "-std=c++11", "-I" + str(ROOT), source, "-o", binary], check=True)
    return binary


def run(binary, folder, scene, soot=None):
    command = [binary, scene, *([str(soot)] if soot is not None else [])]
    return subprocess.run(command, cwd=folder, check=True, capture_output=True, text=True).stdout.splitlines()


def models(binary, folder, scene, soot=None):
    lines = run(binary, folder, scene, soot)
    return {int(a): int(b) for a, b in (line.split() for line in lines if not line.startswith("text "))}


def texts(binary, folder, scene):
    lines = run(binary, folder, scene)
    return {int(line.split(" ", 2)[1]): line.split(" ", 2)[2] for line in lines if line.startswith("text ")}


# the head unit writes texts in a font of its own, as wide as Arial at this size, and cuts what has no room
def head_unit_font():
    for name in ("LiberationSans-Regular.ttf", "arial.ttf"):
        try:
            return ImageFont.truetype(name, 36)
        except OSError:
            continue
    return font(36)


def cut_to(words, face, room):
    if face.getlength(words) <= room:
        return words
    while words and face.getlength(words + "...") > room:
        words = words[:-1]
    return words + "..."


def compose(panel, chosen, split=False, words=None):
    canvas = Image.new("RGBA", (694 if split else 1032, 382), BACKGROUND)
    for model, (_, places) in panel.spots.items():
        if split in places and model in chosen:
            canvas.alpha_composite(panel.images[chosen[model]].convert("RGBA"), places[split])
    draw, face = ImageDraw.Draw(canvas), head_unit_font()
    for model, (x, y, width), split_x in labels.places():
        left = split_x if split else x
        if words and words.get(model) and left < canvas.width:
            shown = cut_to(words[model], face, width - labels.INSET)
            draw.text((left + labels.INSET, y + 33), shown, "#a9b4c4", font=face, anchor="ls")
    return canvas


# the toolbar buttons under one another, the DPF page's one highlighted
def buttons(panel):
    drawn = (55305, 55300, 55301, 55302, 55303, 55304, 55307, 55306)
    strip = Image.new("RGBA", (90, 14 + 48*len(drawn)), BACKGROUND)
    strip.paste(Image.new("RGBA", (70, 46), (190, 24, 32, 255)), (10, 57))
    for index, image in enumerate(drawn):
        strip.alpha_composite(panel.images[image], (19, 12 + 48*index))
    return strip


def main(folder, images):
    folder.mkdir(parents=True, exist_ok=True)
    panel = Panel()
    for _ in panel.generate(folder / "Dpf.xml"):
        pass
    binary = dump_tool(folder)
    for name, scene, soot in (("welcome", "welcome", None), ("welcome-lights", "lights", None),
                              ("welcome-doors", "doors", None), ("welcome-low", "low", None),
                              ("welcome-dome", "dome", None),
                              ("welcome-hood", "hood", None), ("welcome-boot", "boot", None),
                              ("welcome-open", "open", None),
                              ("dpf-monitor", "monitor", None), ("dpf-statistics", "statistics", None),
                              ("dpf-monitor-full", "monitor", 450), ("dpf-monitor-empty", "monitor", 40),
                              ("dpf-regenerating", "running", None), ("dpf-blocked", "locked", None),
                              ("faults", "faults", None),
                              ("faults-clear", "clear", None)):
        chosen = models(binary, folder, scene, soot)
        compose(panel, chosen, words=texts(binary, folder, scene)).save(images / f"{name}.png")
    for page in ("engine", "turbo", "injection", "battery"):
        compose(panel, models(binary, folder, page)).save(images / f"{page}.png")
        compose(panel, models(binary, folder, page), True).save(images / f"{page}-split.png")
    six = Panel(cylinders=6)
    for _ in six.generate(folder / "Dpf.xml"):
        pass
    compose(six, models(binary, folder, "injection-six")).save(images / "injection-six.png")
    for split in (False, True):
        name = "gearbox-split" if split else "gearbox"
        chosen, words = models(binary, folder, "gearbox"), texts(binary, folder, "gearbox")
        compose(panel, chosen, split, words).save(images / f"{name}.png")
    for scene in ("monitor", "statistics"):
        chosen, words = models(binary, folder, scene), texts(binary, folder, scene)
        compose(panel, chosen, True, words).save(images / f"dpf-split-{scene}.png")
    compose(panel, models(binary, folder, "welcome"), True).save(images / "welcome-split.png")
    buttons(panel).save(images / "toolbar.png")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
