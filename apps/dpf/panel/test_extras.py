# SPDX-License-Identifier: GPL-3.0-only
# checks of the welcome page, the fault codes, the notices and the text components
import split_screen

PRESSURES = 52  # the pictures of each wheel's pressure
EXTRAS = [*range(55004, 55009), *range(55305, 55309), *range(55800, 55811), *range(55820, 55823),
          *range(55830, 55832), *(56000 + 100*wheel + i for wheel in range(4) for i in range(PRESSURES)),
          *range(56400, 56427)]
FULL, HALF, PICTURE, MOVING, REAR = (1024, 374), (690, 374), (480, 298), (420, 356), (730, 290)
# the models of the toolbar buttons and their images: welcome, filter, four pages, gearbox, fault codes
BUTTONS = ((95, 55305), (30, 55300), (97, 55301), (98, 55302), (99, 55303), (93, 55304), (94, 55307), (92, 55306))


def check_extras(images):
    assert [images[i].size for i in range(55004, 55009)] == [FULL, FULL, HALF, FULL, HALF]
    assert images[55004].tobytes() != images[55005].tobytes()
    assert all(images[i].size == (52, 40) and images[i].getbbox() for i in range(55305, 55309))
    check_car(images)
    assert all(images[i].size == PICTURE and images[i].getbbox() for i in (*range(55820, 55823), *range(55830, 55832)))


# what opens on the car and the pressures have the size of the slot of their wheel's model
def check_car(images):
    opened = (MOVING,)*4 + (PICTURE,)*2 + (REAR,)*5
    assert [images[55800 + i].size for i in range(len(opened))] == list(opened)
    empty = {i for i in range(len(opened)) if not images[55800 + i].getbbox()}
    assert empty == {5, 10}, empty
    assert len({images[55800 + i].tobytes() for i in range(len(opened)) if i not in empty}) == len(opened) - 2
    for wheel, size in enumerate((MOVING, PICTURE, REAR, REAR)):
        states = [images[56000 + 100*wheel + i] for i in range(PRESSURES)]
        assert all(image.size == size and image.getbbox() for image in states), wheel
        assert len({image.tobytes() for image in states}) == PRESSURES, wheel
    # without a colour or a lit indicator a tyre picture is empty, every other one differs
    for first, count in ((56400, 6), (56406, 6), (56412, 9)):
        pictures = [images[first + i] for i in range(count)]
        assert not pictures[0].getbbox() and all(image.getbbox() for image in pictures[1:]), first
        assert len({image.tobytes() for image in pictures}) == count and pictures[0].size == images[55100].size, first
    # with the cabin lit every one of the rear left pictures shows something, its own tyre on top
    lit = [images[56421 + i].convert("RGBA") for i in range(6)]
    assert all(image.getbbox() and image.size == images[55100].size for image in lit)
    assert len({image.tobytes() for image in lit}) == 6


# the buttons take their icons from their own models, and each text has a model and a place on the full screen
def check_buttons(tree, models, flag):
    for model, image in BUTTONS:
        assert models.pop(model) == (56892 if flag and model == 30 else image), model
    state = tree.find(".//toolbarHmiState")
    buttons = [(int(b.get("action")), int(b.get("imageModel"))) for b in state.findall("toolbarComponents/button")]
    assert buttons == [(21 + i, model) for i, (model, _) in enumerate(BUTTONS)]
    labels = state.findall("components/label")
    assert [int(label.get("model")) for label in labels] == sorted(int(label.get("model")) for label in labels)
    assert {int(label.get("model")) for label in labels} == set(range(200, 225))
    for label in labels:
        assert tree.find(f".//raDataModel[@id='{label.get('model')}']") is not None
        size = {p.get("id"): p.get("value") for p in label.iter("property")}
        x, y, width, height = (int(size[key]) for key in ("20", "21", "9", "10"))
        assert 0 <= x <= 1024 - width + 16 and 8 <= y <= 382 - height, label.get("model")
        beside = [int(a.get("value")) for a in label.iter("assignment") if a.get("conditionValue") == "1"]
        # the fault table is hidden beside the split screen, the other figures move with their page
        if int(label.get("model")) < 209:
            assert beside == [split_screen.HIDDEN]
        else:
            assert len(beside) <= 1 and (not beside or beside[0] + width <= split_screen.WIDTH + 16)
