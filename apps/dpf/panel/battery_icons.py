# SPDX-License-Identifier: GPL-3.0-only
# the line icons of the cards on the battery page
from math import cos, pi, sin

from page_icons import new


def bolt():
    pen = new()
    pen.outline((22, 2), (8, 22), (18, 22), (15, 36), (30, 15), (20, 15))
    return pen.result()


def ampere():
    pen = new()
    pen.circle(19, 19, 15.5)
    pen.line((11, 29), (19, 9), (27, 29))
    pen.line((14.5, 22), (23.5, 22))
    return pen.result()


def alternator():
    pen = new()
    pen.circle(19, 19, 15)
    pen.circle(19, 19, 5)
    for k in range(6):
        a = 2*pi*k/6
        pen.line((19 + 8*cos(a), 19 + 8*sin(a)), (19 + 12*cos(a + 0.35), 19 + 12*sin(a + 0.35)))
    return pen.result()


def chip():
    pen = new()
    pen.rounded(((9, 9), (29, 29)), 3)
    pen.rounded(((15, 15), (23, 23)), 1)
    for v in (14, 19, 24):
        for start, end in (((v, 3), (v, 9)), ((v, 29), (v, 35)), ((3, v), (9, v)), ((29, v), (35, v))):
            pen.line(start, end)
    return pen.result()
