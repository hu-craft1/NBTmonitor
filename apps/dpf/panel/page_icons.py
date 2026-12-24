# SPDX-License-Identifier: GPL-3.0-only
# the line icons of the cards on the engine, turbo, injection and battery pages
from math import cos, pi, radians, sin

from icons import SIZE, TINT
from shapes import Pen


def new():
    return Pen(SIZE, color=TINT)


def waves(pen, left, ys):
    for y in ys:
        pen.line(*[(left + i*4, y + (-1.5 if i % 2 else 1.5)) for i in range(9)])


def road():
    pen = new()
    pen.line((12, 5), (4, 33))
    pen.line((26, 5), (34, 33))
    for top, bottom in ((7, 12), (17, 23), (28, 33)):
        pen.line((19, top), (19, bottom))
    return pen.result()


def speed():
    pen = new()
    pen.arc(19, 21, 15.5, 150, 30)
    for d in range(150, 391, 40):
        pen.line((19 + 11*cos(radians(d)), 21 + 11*sin(radians(d))),
                 (19 + 14*cos(radians(d)), 21 + 14*sin(radians(d))))
    pen.line((19, 21), (27, 16))
    pen.dot(19, 21, 2.6)
    pen.line((13, 32), (25, 32))
    return pen.result()


def coolant():
    pen = new()
    pen.rounded(((15.5, 3), (22.5, 21)), 3.5)
    pen.dot(19, 23, 5)
    pen.line((19, 23), (19, 9))
    for y in (8, 14):
        pen.line((25, y), (30, y))
    waves(pen, 3, (31, 35.5))
    return pen.result()


def fuel():
    pen = new()
    pen.rounded(((7, 5), (23, 34)), 3)
    pen.rounded(((10.5, 9), (19.5, 17)), 1)
    pen.line((4, 34), (26, 34))
    pen.line((23, 14), (28, 17), (28, 27), (31, 29.5), (33, 26), (33, 13), (28, 8))
    return pen.result()


def target():
    pen = new()
    pen.circle(19, 19, 13)
    pen.circle(19, 19, 6)
    pen.dot(19, 19, 1.8)
    for start, end in (((19, 2), (19, 9)), ((19, 29), (19, 36)), ((2, 19), (9, 19)), ((29, 19), (36, 19))):
        pen.line(start, end)
    return pen.result()


def level():
    pen = new()
    pen.line((10, 4), (16, 14))
    pen.line((10, 4), (4, 14))
    pen.arc(10, 15, 6.1, -10, 190)
    for y in (12, 20):
        pen.line((24, y), (34, y))
    waves(pen, 3, (29, 35))
    return pen.result()


def wheel():
    pen = new()
    pen.circle(19, 19, 15)
    for k in range(7):
        a = 2*pi*k/7
        pen.line((19 + 3*cos(a), 19 + 3*sin(a)), (19 + 8*cos(a + 0.5), 19 + 8*sin(a + 0.5)),
                 (19 + 12*cos(a + 1), 19 + 12*sin(a + 1)))
    pen.dot(19, 19, 3)
    return pen.result()


def air():
    pen = new()
    pen.line((3, 12), (22, 12))
    pen.arc(22, 8.5, 3.5, 180, 90)
    pen.line((3, 19), (30, 19))
    pen.arc(30, 15, 4, 180, 90)
    pen.line((3, 26), (19, 26))
    pen.arc(19, 29.5, 3.5, 270, 180)
    return pen.result()


def intake():
    pen = new()
    pen.rounded(((24, 3), (31, 23)), 3.5)
    pen.dot(27.5, 27, 5.5)
    pen.line((27.5, 27), (27.5, 10))
    pen.line((3, 14), (17, 14))
    pen.line((13, 10), (17, 14), (13, 18))
    pen.line((3, 24), (14, 24))
    return pen.result()


def weather():
    pen = new()
    pen.circle(15, 14, 7)
    for k in range(8):
        a = 2*pi*k/8
        pen.line((15 + 10*cos(a), 14 + 10*sin(a)), (15 + 12.5*cos(a), 14 + 12.5*sin(a)))
    pen.arc(22, 30, 5, 90, 270)
    pen.arc(29, 28, 7, 180, 360)
    pen.arc(33, 31, 4, 270, 90)
    pen.line((22, 35), (33, 35))
    return pen.result()


def drop():
    pen = new()
    pen.line((19, 4), (29, 21))
    pen.line((19, 4), (9, 21))
    pen.arc(19, 24, 10.3, -18, 198)
    pen.arc(19, 24, 5.5, 90, 170)
    return pen.result()
