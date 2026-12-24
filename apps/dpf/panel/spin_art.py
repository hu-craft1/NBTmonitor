# SPDX-License-Identifier: GPL-3.0-only
# the moving layer of the engine and turbo pictures: their wheels in further rotation phases
from PIL import Image, ImageChops

import pages_art as art

# where the strips of the three further rotation phases belong on their render: left, top, right, bottom
SPINS = {"engine": (65, 127, 143, 259), "turbo": (136, 125, 224, 230)}


# only the pixels that differ from the still picture stay
def changed(turned, still):
    red, green, blue, alpha = ImageChops.difference(turned, still).split()
    most = ImageChops.lighter(ImageChops.lighter(red, green), ImageChops.lighter(blue, alpha))
    kept = Image.new("RGBA", turned.size)
    kept.paste(turned, mask=most.point(lambda d: 255 if d > 6 else 0))
    return kept


# phases 1 to 3; phase 0 is the picture itself, so the layer stays empty for it
def spin(page):
    render = Image.open(art.HERE / f"{page}.png").convert("RGBA")
    strip = Image.open(art.HERE / f"{page}-spin.png").convert("RGBA")
    left, top, right, bottom = SPINS[page]
    width, still = right - left, art.picture(page)
    offset = (art.MOVING_AT[0] - art.SLOT[0], art.MOVING_AT[1] - art.SLOT[1])
    box = (*offset, offset[0] + art.MOVING[0], offset[1] + art.MOVING[1])
    for phase in range(3):
        turned = render.copy()
        turned.alpha_composite(strip.crop((phase*width, 0, (phase+1)*width, bottom - top)), (left, top))
        yield changed(art.picture(page, turned), still).crop(box)
