# SPDX-License-Identifier: GPL-3.0-only
# the line icons of the filter's six cards and of the toolbar buttons
from math import cos, radians, sin

from draw import font
from shapes import Pen

TINT = "#bcc4cf"
SIZE = 38


def soot():
    pen = Pen(SIZE, color=TINT)
    for row, count in enumerate((1, 2, 3)):
        for i in range(count):
            pen.circle(19 + (2*i - row)*5.2, 9 + row*9, 3.1)
    return pen.result()


def ash():
    pen = Pen(SIZE, color=TINT)
    pen.outline((3, 30), (19, 8), (35, 30))
    for x, y in ((14, 25), (19, 21), (24, 25), (10, 27.5), (28, 27.5), (19, 27), (15, 28.5), (23, 28.5)):
        pen.dot(x, y, 1.0)
    return pen.result()


def road():
    pen = Pen(SIZE, color=TINT)
    pen.line((12, 5), (4, 33))
    pen.line((26, 5), (34, 33))
    for top, bottom in ((7, 12), (17, 23), (28, 33)):
        pen.line((19, top), (19, bottom))
    return pen.result()


def thermometer():
    pen = Pen(SIZE, color=TINT)
    pen.rounded(((14.5, 3), (23.5, 25)), 4.5)
    pen.dot(19, 29, 6.2)
    pen.line((19, 29), (19, 11))
    for y in (8, 14, 20):
        pen.line((28, y), (33, y))
    return pen.result()


def gauge():
    pen = Pen(SIZE, color=TINT)
    pen.circle(19, 19, 15.5)
    for degrees in range(-210, 31, 40):
        pen.line((19 + 10.5*cos(radians(degrees)), 19 + 10.5*sin(radians(degrees))),
                 (19 + 13*cos(radians(degrees)), 19 + 13*sin(radians(degrees))))
    pen.line((19, 19), (26.5, 11.5))
    pen.dot(19, 19, 2.4)
    return pen.result()


# a circular arrow: the arc, then two barbs back from its tip
def turn(pen, start, end):
    pen.arc(19, 19, 12.5, start, end)
    x, y = 19 + 12.5*cos(radians(end)), 19 + 12.5*sin(radians(end))
    ahead, across = (-sin(radians(end)), cos(radians(end))), (cos(radians(end)), sin(radians(end)))
    for side in (-1, 1):
        pen.line((x, y), (x - 5*ahead[0] + 4*side*across[0], y - 5*ahead[1] + 4*side*across[1]))


def regeneration():
    pen = Pen(SIZE, color=TINT)
    turn(pen, 200, 340)
    turn(pen, 20, 160)
    return pen.result()


# a canister with a pipe on each side, the honeycomb inside and two straps, the size of the factory flag
def toolbar():
    pen = Pen(52, 40, "#f2f4f7", 2.2)
    pen.rounded(((9, 9), (43, 31)), 8)
    for x in (15, 37):
        pen.line((x, 9.5), (x, 30.5))
    for x in (21, 26, 31):
        pen.line((x, 14), (x, 26))
    for y in (17, 23):
        pen.line((18, y), (34, y))
    pen.line((1, 20), (9, 20))
    pen.line((43, 20), (51, 20))
    return pen.result()


def button():
    return Pen(52, 40, "#f2f4f7", 2.2)


def toolbar_engine():
    pen = button()
    pen.outline((13, 13), (20, 13), (20, 10), (34, 10), (34, 13), (39, 17), (43, 17), (43, 30), (38, 30),
                (34, 33), (17, 33), (13, 28))
    for points in (((27, 10), (27, 6)), ((21, 6), (33, 6)), ((13, 21), (7, 21)), ((7, 15), (7, 28)),
                   ((43, 22), (48, 22)), ((48, 17), (48, 29))):
        pen.line(*points)
    return pen.result()


def toolbar_turbo():
    pen = button()
    pen.arc(23, 23, 14, 320, 270)
    for points in (((23, 9), (44, 9)), ((34, 14), (44, 14)), ((44, 6), (44, 17))):
        pen.line(*points)
    pen.circle(23, 23, 7.5)
    for k in range(5):
        a = 72*k
        pen.line((23 + 1.5*cos(radians(a)), 23 + 1.5*sin(radians(a))),
                 (23 + 5.5*cos(radians(a + 52)), 23 + 5.5*sin(radians(a + 52))))
    return pen.result()


def toolbar_injector():
    pen = button()
    pen.rounded(((21, 1), (30, 8)), 1.5)
    pen.outline((30, 2), (37, 1), (38, 6), (30, 7))
    pen.rounded(((18, 8), (33, 17)), 2)
    pen.line((21, 17), (21, 24), (23.5, 28), (25.5, 31))
    pen.line((30, 17), (30, 24), (27.5, 28), (25.5, 31))
    pen.line((21, 22), (30, 22))
    for x, y in ((25.5, 36), (19.5, 35), (31.5, 35), (14, 33), (37, 33)):
        pen.dot(x, y, 1.6)
    return pen.result()


def toolbar_battery():
    pen = button()
    pen.rounded(((7, 10), (45, 34)), 3)
    for box in (((11, 5), (19, 10)), ((33, 5), (41, 10))):
        pen.rounded(box, 1)
    for points in (((13, 22), (21, 22)), ((31, 22), (39, 22)), ((35, 18), (35, 26))):
        pen.line(*points)
    return pen.result()


# the welcome page: the maker's hexagon
def toolbar_welcome():
    pen = button()
    corners = [(26 + 19*cos(radians(a)), 20 + 19*sin(radians(a))) for a in range(-90, 270, 60)]
    pen.outline(*corners)
    pen.draw.text((104, 82), "HU", pen.color, font=font(76, "Bold"), anchor="mm")
    return pen.result()


def toolbar_faults():
    pen = button()
    pen.outline((26, 6), (44, 35), (8, 35))
    pen.line((26, 17), (26, 25))
    pen.dot(26, 30, 1.9)
    return pen.result()


# the gearbox: the pattern of a gear lever
def toolbar_gearbox():
    pen = button()
    for x in (14, 26, 38):
        pen.line((x, 10), (x, 30))
        for y in (8, 32):
            pen.circle(x, y, 2.8)
    pen.line((14, 20), (38, 20))
    return pen.result()


# clear the fault codes: a bin
def toolbar_clear():
    pen = button()
    pen.line((14, 11), (38, 11))
    pen.line((21, 11), (21, 6), (31, 6), (31, 11))
    pen.line((17, 11), (19, 35), (33, 35), (35, 11))
    for x in (23, 29):
        pen.line((x, 17), (x, 29))
    return pen.result()
