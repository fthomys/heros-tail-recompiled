"""What the launcher's menus are made of, as 3D things seen straight from the front. Blender runs it:

    blender -b -P tools/launcher_kit.py -- WORK           everything into WORK/kit.npz and WORK/kit.json
    blender -b -P tools/launcher_kit.py -- WORK panel     the leather behind the pages, WORK/panel.npz

x goes to the right and z up, one unit is 100 pixels of the stage. tools/launcher_art.py calls it and turns the
sheet into assets/launcher/kit.png and runtime/launcher/kit_places.h. All shapes are our own.
"""

import json
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy
import numpy as np
from mathutils import Euler, Vector, noise

from launcher_shapes import (FACING, Material, ball, box, crystal, dabs, empty, glowing, grid, horn, lamp, lathe, light_only, link, mesh, painted, plain, render, shaded, spline,
                             start, timber, tube, worn)

ARGUMENTS = sys.argv[sys.argv.index("--") + 1:]
WORK, MODE = ARGUMENTS[0], (ARGUMENTS[1:] or ["kit"])[0]
FONTS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "third_party", "fonts")
GEM_FRAMES = 12
ICONS = ("play", "discs", "saves", "settings", "textures", "tools", "quit", "display", "graphics", "sound", "controls", "keys", "pad", "star", "system", "folder", "log", "plus", "cross", "back")
# Left, top, width and height of each part on the sheet.
SHEET = (1500, 1290)
PLACES = {"emblem": (0, 0, 860, 570), "ring": (870, 0, 200, 200), "plate": (870, 210, 420, 92), "button": (870, 312, 420, 92), "toggle on": (1300, 210, 120, 60), "toggle off": (1300, 280, 120, 60),
          "arrow": (1300, 350, 60, 60), "dot on": (1370, 350, 30, 34), "dot off": (1410, 350, 30, 34), "corner": (1080, 0, 130, 130), "key": (1220, 0, 72, 72), "wide key": (1300, 0, 180, 72),
          "round": (1220, 82, 64, 64), "bumper": (1300, 82, 100, 64), "trigger": (1410, 82, 72, 72), "bar": (870, 414, 560, 48),
          "nest": (1080, 140, 130, 64), "egg whole": (870, 470, 100, 120), "egg cracked": (980, 470, 100, 120), "egg open": (1090, 470, 100, 120),
          **{f"gem {i}": (10 + i * 70, 580, 60, 72) for i in range(GEM_FRAMES)}, **{f"icon {name}": (10 + i % 10 * 110, 670 + i // 10 * 110, 100, 100) for i, name in enumerate(ICONS)},
          "stone": (10, 890, 390, 390), "stone light": (410, 890, 390, 390), "small stone": (1200, 470, 200, 170), "small stone light": (1200, 650, 200, 170)}


def middle(name):
    left, top, wide, high = PLACES[name]
    return Vector(((left + wide / 2) / 100, 0, -(top + high / 2) / 100))


def scaled_tail(m, control, thick, size=1.0):
    """A dragon's tail along these points: scales in rows, horn plates on its back, a fan of five spines."""
    count, path = 420, spline([Vector(point) for point in control], 420)
    length = [0.0]
    for a, b in zip(path[:-1], path[1:]):
        length.append(length[-1] + (b - a).length)
    total, frames, side = length[-1], [], None
    for i in range(count):
        ahead = (path[min(i + 1, count - 1)] - path[max(i - 1, 0)]).normalized()
        side = ahead.cross(Vector((0, 1, 0))).normalized() if side is None else (side - ahead * side.dot(ahead)).normalized()
        frames.append((ahead, side, side.cross(ahead)))

    def radius(s):
        return thick * (1 - s / total) ** .85 + thick * .10

    points = [tuple(path[i] + (frames[i][1] * math.cos(2 * math.pi * k / 40) + frames[i][2] * math.sin(2 * math.pi * k / 40)) * radius(length[i]) * .97) for i in range(count) for k in range(40)]
    mesh("tail", points, grid(40, count, True), m["skin"])
    across, down, shape = 9, 10, []
    for v in range(down):
        y = v / (down - 1)
        half = .5 * math.sqrt(max(0, 1 - ((y - .45) / .55) ** 2.2)) if y > .45 else .5 * (.82 + .18 * y / .45)
        shape += [(x * half, y, .10 * (1 - x * x) * (1 - .4 * y) + .16 * y - .02 + .05 * math.exp(-(x / .25) ** 2)) for x in np.linspace(-1, 1, across)]
    shape, faces, own = np.array(shape), grid(across, down), random.Random(5)
    on_scale = np.array([(u / (across - 1), v / (down - 1)) for v in range(down) for u in range(across)])
    blocks, sides, tones, s, row, i = [], [], [], .02, 0, 0
    while s < total * .985:
        while i < count - 2 and length[i + 1] < s:
            i += 1
        r, (ahead, side, up) = radius(s), frames[i]
        around = max(9, round(13 + 5 * r / thick))
        wide = 2 * math.pi * r / around * 1.22
        at = path[i].lerp(path[i + 1], (s - length[i]) / max(1e-6, length[i + 1] - length[i]))
        for k in range(around):
            a = 2 * math.pi * (k + .5 * (row % 2)) / around
            out = side * math.cos(a) + up * math.sin(a)
            forward, grow = (ahead - out * (.9 * thick / total)).normalized(), wide * (1 + own.uniform(-.05, .05))
            sides.append(faces + len(blocks) * len(shape))
            blocks.append(np.outer(shape[:, 0] * grow, forward.cross(out)) + np.outer(shape[:, 1] * grow * 1.25, forward) + np.outer(shape[:, 2] * grow * .9, out) + np.array(at + out * r * .97))
            tones.append(np.full(len(shape), own.random() * .5 + .5 * max(0, out.z * .6 + .4)))
        s += wide * .62
        row += 1
    mesh("scales", np.concatenate(blocks), np.concatenate(sides), m["scales"], vein=np.concatenate(tones), uv=np.tile(on_scale, (len(blocks), 1))).modifiers.new("solid", "SOLIDIFY").thickness = .012 * size
    s, i = thick * .4, 0
    while s < total * .90:
        while i < count - 2 and length[i + 1] < s:
            i += 1
        r, (ahead, side, up) = radius(s), frames[i]
        out = side * size                       # the back is on the outside of the curl
        high, points = r * .75 + .05 * thick, []
        for level in range(14):
            t = level / 13
            wide, at = (1 - t) ** .8, path[i] + out.normalized() * (r * .9 + high * t) + ahead * (high * .75 * t * t)
            for a, b in ((1, 0), (.55, 1), (-.55, 1), (-1, 0), (-.55, -1), (.55, -1)):
                points.append(tuple(at + ahead * a * high * .52 * wide + up * b * high * .16 * wide))
        mesh("plate", points, grid(6, 14, True), m["horn"])
        s += high * 1.25
    ahead, side, up = frames[-1]
    tip, spines, long = path[-1] - ahead * .3 * thick, 5, [1.05, 1.5, 1.75, 1.5, 1.05]
    angles, across, down, points, uv = np.linspace(-62, 62, spines), 33, 20, [], []
    for b in range(down):
        t = b / (down - 1)
        for a in range(across):
            k = min(a // 8, spines - 2)
            f = a / 8 - k
            turn = math.radians(angles[k] * (1 - f) + angles[k + 1] * f) * (.55 + .45 * t)
            reach = (long[k] * (1 - f) + long[k + 1] * f) * (1 - .30 * math.sin(math.pi * f) * t) * thick * 1.9
            points.append(tuple(tip + (ahead * math.cos(turn) + side * math.sin(turn)) * reach * t - up * .12 * thick * math.sin(math.pi * f) * t))
            uv.append((a / (across - 1), t))
    fin = mesh("fin", points, grid(across, down), m["fin"], uv=uv)
    fin.modifiers.new("solid", "SOLIDIFY").thickness = .03 * thick
    for k in range(spines):
        line = [Vector(points[b * across + k * 8]) for b in range(0, down, 3)]
        spine = tube([*line, line[-1] + (line[-1] - line[-2]) * .55], .11 * thick, m["horn"])
        for n, point in enumerate(spine.data.splines[0].bezier_points):
            point.radius = 1.0 - .85 * n / len(line)


def letters(text, size, at, m, deep, turn=0.0, tall=1.0):
    """Thick letters: a golden face on a violet block."""
    made = []
    for material, extrude, bevel, away in ((m["letter"], .05 * size, .030 * size, 0), (m["block"], deep, .075 * size, .10 * size)):
        curve = bpy.data.curves.new(text, "FONT")
        curve.body, curve.font = text, bpy.data.fonts.load(os.path.join(FONTS, "title.ttf"), check_existing=True)
        curve.size, curve.align_x, curve.align_y = size, "CENTER", "CENTER"
        curve.extrude, curve.bevel_depth, curve.bevel_resolution, curve.offset = extrude, bevel, 4, (-.012 if away == 0 else .030) * size
        curve.materials.append(material)
        thing = link(bpy.data.objects.new(text, curve))
        thing.location, thing.rotation_euler, thing.scale = Vector(at) + Vector((0, away + (extrude if away else 0), 0)), (math.pi / 2, -turn, 0), (1, tall, 1)
        made.append(thing)
    return made


def on_arc(text, size, at, bend, m, deep, spacing=1.0, swell=.0):
    """Letters along a flat arc, larger towards its ends by `swell`."""
    face = bpy.data.fonts.load(os.path.join(FONTS, "title.ttf"), check_existing=True)
    widths = []
    for letter in text:
        curve = bpy.data.curves.new("measure", "FONT")
        curve.body, curve.font, curve.size = letter if letter != " " else "n", face, size
        thing = link(bpy.data.objects.new("measure", curve))
        bpy.context.view_layer.update()
        widths.append(thing.dimensions.x * (.55 if letter == " " else 1) + .055 * size * spacing)
        bpy.data.objects.remove(thing)
    whole, x = sum(widths), 0
    for letter, wide in zip(text, widths):
        t = ((x + wide / 2) / whole - .5) * 2
        x += wide
        if letter != " ":
            a = t * bend
            letters(letter, size * (1 + swell * t * t), Vector(at) + Vector((whole / 2 * t * (1 - .06 * bend * bend), -.02 * t, -whole / 2 * bend / 2 * t * t)), m, deep, a, 1 + swell * .5 * t * t)


def make_emblem(m):
    at = middle("emblem") + Vector((0, 0, -.10))
    path = [(-2.35, 1.0, .55), (-3.25, .90, .02), (-3.52, .80, -.85), (-2.75, .74, -1.62), (-1.3, .70, -1.98), (.5, .70, -2.05), (2.3, .70, -1.80), (3.42, .70, -1.05), (3.62, .72, .15), (3.12, .74, 1.20), (2.28, .60, 1.78), (1.55, .42, 1.98)]
    scaled_tail(m, [tuple(at + Vector(p)) for p in path], .46, -1.0)
    on_arc("HERO'S", 1.95, at + Vector((-.38, 0, 1.02)), .22, m, .26, 1, .12)
    on_arc("TAIL", 2.10, at + Vector((.20, -.12, -.62)), -.10, m, .28, 1.1, .05)
    # The ribbon with the second word, on which the launcher does not write.
    across, points = 120, []
    for row in range(10):
        for i in range(across):
            t = i / (across - 1) * 2 - 1
            fold = .10 * math.sin(t * 3.1) + .05 * math.sin(t * 9)
            points.append(tuple(at + Vector((t * 2.35, -.42 - fold * .5 - .10 * math.cos(t * 1.5), -1.94 + .12 * t * t + (row / 9 - .5) * .56 + .05 * math.sin(t * 4)))))
    mesh("ribbon", points, grid(across, 10), m["ribbon"]).modifiers.new("solid", "SOLIDIFY").thickness = .03
    for side in (-1, 1):
        end = [tuple(at + Vector((side * (2.02 + .95 * u), -.16 + .10 * math.sin(u * 4), -1.98 + (v - .5) * .54 * (1 - .0 * u) - .12 * u + (.12 * (abs(v - .5) * 2 - 1) if u > .95 else 0)))) for v in np.linspace(0, 1, 5) for u in np.linspace(0, 1, 14)]
        mesh("end", end, grid(14, 5), m["ribbon dark"]).modifiers.new("solid", "SOLIDIFY").thickness = .03
    curve = bpy.data.curves.new("word", "FONT")
    curve.body, curve.font = "RECOMPILED", bpy.data.fonts.load(os.path.join(FONTS, "title.ttf"), check_existing=True)
    curve.size, curve.align_x, curve.align_y, curve.extrude, curve.bevel_depth, curve.space_character = .40, "CENTER", "CENTER", .02, .010, 1.22
    curve.materials.append(m["cream"])
    word = link(bpy.data.objects.new("word", curve))
    word.location, word.rotation_euler = at + Vector((0, -.60, -1.90)), FACING


def cut_gem(at, size, material, turn=0.0, tall=1.0):
    sides, points = 6, []
    for r, z in ((.001, -1.15), (.52, -.35), (.60, .12), (.40, .62), (.001, .72)):
        points += [(r * math.cos(2 * math.pi * k / sides + turn) * size, r * math.sin(2 * math.pi * k / sides + turn) * size, z * size * tall) for k in range(sides)]
    thing = mesh("gem", points, grid(sides, 5, True), material, False)
    bevel = thing.modifiers.new("bevel", "BEVEL")
    bevel.width, bevel.segments = size * .035, 2
    thing.location = at
    return thing


def rounded(wide, high, radius, steps=10, wobble=0.0, seed=0):
    """The outline of a plate with round corners, a little uneven."""
    points = []
    for cx, cz, first in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(steps):
            a = math.radians(first + 90 * i / (steps - 1))
            points.append(Vector((cx * (wide / 2 - radius) + radius * math.cos(a), 0, cz * (high / 2 - radius) + radius * math.sin(a))))
    return [p * (1 + wobble * noise.noise(Vector((p.x * 1.7, seed, p.z * 1.7)))) for p in points]


def plate(at, wide, high, radius, deep, material, rim=None, thick=.05, wobble=.02, seed=0, sunk=0.0):
    outline = rounded(wide, high, radius, 12, wobble, seed)
    count, points = len(outline), []
    for shrink, y in ((1.0, .10), (1.0, -deep * .4), (1 - .10 * min(1, .5 / high), -deep * .85), (1 - .20 * min(1, .5 / high), -deep + sunk), (.5, -deep + sunk), (.001, -deep + sunk)):
        points += [tuple(Vector(at) + Vector((p.x * (1 - (1 - shrink) * high / wide) if shrink > .4 else p.x * shrink, y, p.z * shrink))) for p in outline]
    thing = mesh("plate", points, grid(count, 6, True), material)
    if rim:
        tube([tuple(Vector(at) + Vector((p.x * (1 - .06 * high / wide), -deep * .72, p.z * .94))) for p in outline[::2]], thick, rim, None, True)
    return thing


def make_parts(m):
    at = middle("plate")
    plate(at, 4.05, .74, .22, .16, m["violet plate"], m["gold"], .045, .015, 1)
    at = middle("button")
    plate(at, 4.05, .76, .30, .22, m["board"], m["gold"], .050, .015, 2)
    for x in (-1.80, 1.80):
        ball(at + Vector((x, -.24, 0)), (.055, .04, .055), m["gold"])
    for name, side, gem in (("toggle on", 1, "gem lit"), ("toggle off", -1, "gem dead")):
        at = middle(name)
        plate(at, 1.08, .46, .22, .12, m["horn dark"] if side < 0 else m["leaf"], m["gold"], .035, 0, 3, .05)
        cut_gem(at + Vector((side * .28, -.24, .02)), .24, m[gem], .3, .95)
    at = middle("arrow")
    arrow = [(-.17, .0, .23), (-.05, .0, .13), (-.05, .0, -.13), (-.17, .0, -.23), (.22, .0, 0)]
    points = [tuple(at + Vector((x * s, y, z * s))) for s, y in ((1.0, .05), (1.0, -.06), (.62, -.15), (.02, -.17)) for x, _, z in arrow]
    thing = mesh("arrow", points, grid(5, 4, True), m["gold"])
    bevel = thing.modifiers.new("bevel", "BEVEL")
    bevel.width, bevel.segments = .02, 3
    cut_gem(middle("dot on") + Vector((0, 0, .02)), .135, m["gem lit"], .2)
    cut_gem(middle("dot off") + Vector((0, 0, .02)), .120, m["gem dead"], .2)
    # A golden horn that holds a corner of a box, its point along the upper edge.
    at = middle("corner")
    horn([(*(at + Vector((-.42, .05, -.56))), .035), (*(at + Vector((-.47, 0, -.20))), .085), (*(at + Vector((-.38, -.05, .22))), .125), (*(at + Vector((-.12, -.05, .42))), .125), (*(at + Vector((.24, 0, .47))), .085), (*(at + Vector((.58, .05, .40))), .025)], 11, m["gold horn"], None, 28)
    cut_gem(at + Vector((-.31, -.22, .30)), .19, m["gem lit"], .4)
    for name, wide in (("key", .60), ("wide key", 1.68)):
        at = middle(name)
        plate(at, wide, .60, .12, .20, m["key stone"], None, 0, .02, 5)
        plate(at + Vector((0, -.17, .03)), wide - .16, .44, .09, .07, m["key face"], None, 0, .02, 6)
    at = middle("round")
    lathe("round", [(.0005, .20), (.12, .19), (.21, .14), (.255, .06), (.265, 0), (.255, -.05)], m["button white"], 48, at=at, turned=FACING)
    tube([tuple(at + Vector((math.cos(a) * .275, -.02, math.sin(a) * .275))) for a in np.linspace(0, 2 * math.pi, 24, endpoint=False)], .030, m["key stone"], None, True)
    plate(middle("bumper"), .88, .48, .20, .18, m["button white"], m["key stone"], .035, 0, 7)
    at = middle("trigger")
    points = [(-.28, -.28), (.28, -.28), (.30, .02), (.22, .26), (.02, .32), (-.20, .26), (-.30, .02)]
    smooth_ = spline([Vector((x, 0, z)) for x, z in (*points, points[0])], 42)[:-1]
    levels = [tuple(at + Vector((p.x * s, y, p.z * s))) for s, y in ((1, .05), (1, -.08), (.88, -.17), (.5, -.20), (.001, -.20)) for p in smooth_]
    mesh("trigger", levels, grid(41, 5, True), m["button white"])
    tube([tuple(at + Vector((p.x * 1.03, -.03, p.z * 1.03))) for p in smooth_[::2]], .030, m["key stone"], None, True)
    at = middle("bar")
    plate(at, 5.45, .36, .17, .12, m["horn dark"], m["gold"], .045, 0, 8, .07)
    at = middle("ring")
    tube([tuple(at + Vector((math.cos(a) * .80, 0, math.sin(a) * .80))) for a in np.linspace(0, 2 * math.pi, 48, endpoint=False)], .115, m["horn dark"], None, True)
    for r in (.93, .67):
        tube([tuple(at + Vector((math.cos(a) * r, -.06, math.sin(a) * r))) for a in np.linspace(0, 2 * math.pi, 48, endpoint=False)], .035, m["gold"], None, True)
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        cut_gem(at + Vector((math.cos(a) * .80, -.13, math.sin(a) * .80)), .105, m["gem lit"], .3)


EGG = [(max(.0005, math.sin(math.pi * i / 47) * (1 + .17 * math.cos(math.pi * i / 47))), -math.cos(math.pi * i / 47)) for i in range(48)]


def make_eggs(m):
    """For the places of the saved games: whole, cracked, open; and a nest for an empty one."""
    own = random.Random(2)

    def nest(at, size):
        for _ in range(90):
            a, r = own.uniform(0, 6.3), .42 + own.gauss(0, .05)
            z = own.uniform(-.05, .09)
            points = [at + Vector((math.cos(a + t) * r * size, math.sin(a + t) * r * size * .5 - .1, (z + .07 * math.sin(t * 6)) * size)) for t in np.linspace(0, .9, 5)]
            tube(points, own.uniform(.010, .020) * size, m["straw" if own.random() < .7 else "twig"])

    nest(middle("nest") + Vector((0, 0, -.06)), 1.25)
    for name in ("egg whole", "egg cracked", "egg open"):
        at = middle(name) + Vector((0, 0, -.44))
        nest(at, 1.0)
        low = at + Vector((0, 0, .05))
        if name == "egg open":
            count, points = 96, []
            for i in range(24):
                for k in range(count):
                    a = 2 * math.pi * k / count
                    edge = .34 + .10 * abs(((k / count * 9) % 1) * 2 - 1)
                    z = edge * i / 23
                    r = .33 * EGG[min(47, int(math.acos(max(-1, min(1, 1 - 2 * z / .84))) / math.pi * 47 + .5))][0]
                    points.append((r * math.cos(a), r * math.sin(a), z))
            shell = mesh("shell", points, grid(count, 24, True), m["egg"])
            shell.modifiers.new("solid", "SOLIDIFY").thickness = .025
            shell.location = low
            cut_gem(low + Vector((0, -.05, .52)), .30, m["gem lit"], .3, 1.0)
            continue
        egg = lathe("egg", [(r * .33, (z + 1) * .42) for r, z in EGG], m["egg"], 72, at=low)
        if name == "egg cracked":
            for path in (((-.26, .50), (-.13, .58), (-.05, .46), (.06, .55), (.13, .44), (.27, .52)), ((-.05, .46), (-.09, .33), (.0, .25)), ((.06, .55), (.04, .68), (.12, .75))):
                line = []
                for x, z in path:
                    r = .33 * EGG[min(47, int(math.acos(max(-1, min(1, 1 - 2 * z / .84))) / math.pi * 47 + .5))][0]
                    line.append(low + Vector((x, -math.sqrt(max(0, r * r - x * x)) - .004, z)))
                tube(line, .014, m["crack"])


def make_icons(m):
    at = {name: middle(f"icon {name}") for name in ICONS}
    p = at["play"]
    for side in (-1, 1):
        horn([(*(p + Vector((side * .20, 0, -.40))), .085), (*(p + Vector((side * .33, 0, -.10))), .080), (*(p + Vector((side * .24, 0, .22))), .055), (*(p + Vector((side * .08, 0, .40))), .015)], 7, m["cream horn"], None, 20)
    lathe("light", [(.0005, .02), (.12, .02), (.23, 0)], m["portal"], 40, at=p + Vector((0, .04, -.10)), turned=FACING).scale = (1, 1.35, 1)
    p = at["discs"]
    lathe("disc", [(.075, 0), (.075, .02), (.14, .025), (.15, .02), (.42, .02), (.43, 0)], m["disc"], 72, at=p, turned=(math.pi / 2, .25, .18))
    lathe("hub", [(.075, .02), (.085, .035), (.13, .035), (.14, .02)], m["gold"], 48, at=p, turned=(math.pi / 2, .25, .18))
    p = at["saves"]
    box("chest", (.70, .34, .32), p + Vector((0, 0, -.18)), m["board"], None, .03)
    lid = lathe("lid", [(.0005, -.35), (.20, -.35), (.21, -.33), (.21, .33), (.20, .35), (.0005, .35)], m["board"], 40, at=p + Vector((0, .02, .02)), turned=(0, math.pi / 2, 0))
    lid.scale = (.95, .95, 1)
    for x in (-.24, .24):
        box("band", (.09, .38, .33), p + Vector((x, 0, -.18)), m["gold"], None, .015)
        lathe("bow", [(.212, -.045), (.225, -.045), (.225, .045), (.212, .045)], m["gold"], 40, at=p + Vector((x, .02, .02)), turned=(0, math.pi / 2, 0))
    box("rim", (.74, .37, .05), p + Vector((0, -.005, -.01)), m["gold"], None, .015)
    ball(p + Vector((0, -.22, -.05)), (.075, .05, .085), m["gem lit"])
    p = at["settings"]
    lathe("cog", [(.12, -.06), (.12, .07), (.28, .08), (.31, .05), (.31, -.06)], m["gold"], 48, at=p, turned=FACING)
    for k in range(8):
        a = k * math.pi / 4 + .2
        box("tooth", (.16, .13, .15), p + Vector((.36 * math.cos(a), 0, .36 * math.sin(a))), m["gold"], None, .03, 3, (0, -a, 0))
    lathe("ring", [(.13, .075), (.135, .10), (.17, .10), (.18, .075)], m["violet"], 40, at=p, turned=FACING)
    p = at["textures"]
    lathe("palette", [(.0005, .03), (.34, .03), (.37, .01), (.37, -.03)], m["board"], 48, at=p + Vector((-.04, .05, -.05)), turned=FACING).scale = (1.08, .86, 1)
    for x, z, name in ((-.26, .02, "red"), (-.15, .14, "yellow"), (.02, .15, "green"), (.14, .06, "blue"), (-.20, -.15, "violet dot")):
        ball(p + Vector((x, 0, z)), (.065, .035, .055), m[name])
    tube([p + Vector((-.10, -.10, -.30)), p + Vector((.12, -.12, .02)), p + Vector((.30, -.12, .28))], .035, m["gold"])
    ball(p + Vector((-.16, -.10, -.38)), (.055, .05, .10), m["blue"], (0, .6, 0))
    p = at["tools"]
    tube([p + Vector((-.24, 0, -.36)), p + Vector((0, 0, -.02)), p + Vector((.13, 0, .16))], .050, m["board"])
    box("head", (.50, .20, .20), p + Vector((.12, -.02, .20)), m["steel"], None, .04, 4, (0, .95, 0))
    for d in (-.17, .17):
        box("band", (.05, .22, .22), p + Vector((.12 + d * math.cos(.95), -.02, .20 - d * math.sin(.95))), m["gold"], None, .015, 3, (0, .95, 0))
    p = at["quit"]
    door = [Vector((x, 0, z)) for x, z in ((-.24, -.40), (.24, -.40), (.24, .12), (.17, .30), (0, .40), (-.17, .30), (-.24, .12))]
    points = [tuple(p + Vector((q.x * s, y, q.z * s + (1 - s) * -.05))) for s, y in ((1.22, .06), (1.22, -.05), (1.02, -.07), (1.0, .0), (.001, .0)) for q in door]
    mesh("frame", points, grid(7, 5, True), m["key stone"], False).modifiers.new("bevel", "BEVEL").width = .02
    for x in (-.15, 0, .15):
        box("plank", (.145, .05, .62 if x else .72), p + Vector((x, -.04, -.08 if x else -.03)), m["board"], None, .015)
    ball(p + Vector((.13, -.10, -.06)), (.04, .04, .04), m["gold"])
    p = at["display"]
    for z in (-.30, .30):
        box("bar", (.86, .10, .11), p + Vector((0, 0, z)), m["gold"], None, .03)
    for x in (-.38, .38):
        box("bar", (.11, .10, .70), p + Vector((x, 0, 0)), m["gold"], None, .03)
    box("sky", (.68, .02, .52), p + Vector((0, .03, 0)), m["dusk"], None, 0)
    ball(p + Vector((.13, .01, .08)), (.09, .02, .09), m["yellow"])
    for x, z, r, name in ((-.18, -.27, .26, "leaf"), (.16, -.30, .30, "green")):
        ball(p + Vector((x, .0, z)), (r, .03, .20), m[name])
    for x in (-.38, .38):
        for z in (-.30, .30):
            ball(p + Vector((x, -.05, z)), (.055, .04, .055), m["violet"])
    cut_gem(at["graphics"] + Vector((0, 0, .06)), .44, m["prism"], .25, .95)
    p = at["sound"]
    horn([(*(p + Vector((-.36, 0, -.28))), .045), (*(p + Vector((-.16, 0, -.30))), .075), (*(p + Vector((.06, 0, -.16))), .11), (*(p + Vector((.16, 0, .06))), .16), (*(p + Vector((.20, -.02, .26))), .235)], 9, m["cream horn"], None, 32)
    lathe("mouth", [(.19, -.03), (.25, -.02), (.265, .02), (.24, .05), (.17, .03), (.02, -.10)], m["gold"], 40, at=p + Vector((.205, -.02, .28)), turned=(.25, .16, 0))
    for r in (.17, .28):
        tube([p + Vector((-.20 + r * math.cos(a), -.05, .20 + r * math.sin(a))) for a in np.linspace(2.0, 3.6, 7)], .025, m["gem lit"])
    p = at["controls"]
    for k in range(4):
        a = k * math.pi / 2
        arrow = [(.10, .075), (.24, .075), (.24, .16), (.42, 0), (.24, -.16), (.24, -.075), (.10, -.075)]
        points = [tuple(p + Vector(((x * math.cos(a) - z * math.sin(a)) * s, y, (x * math.sin(a) + z * math.cos(a)) * s))) for s, y in ((1, .05), (1, -.06), (.93, -.10), (.8, -.10)) for x, z in arrow]
        points += [tuple(p + Vector((.25 * math.cos(a), -.10, .25 * math.sin(a))))] * 7
        mesh("arrow", points, grid(7, 5, True), m["gold"], False).modifiers.new("bevel", "BEVEL").width = .012
    ball(p + Vector((0, -.05, 0)), (.115, .09, .115), m["gem lit"])
    p = at["keys"]
    for x, z in ((-.22, -.18), (.0, -.18), (.22, -.18), (.0, .10)):
        plate(p + Vector((x, 0, z)), .21, .25, .05, .13, m["key stone"], None, 0, 0, 5)
        plate(p + Vector((x, -.10, z + .012)), .15, .18, .035, .05, m["key face"], None, 0, 0, 6)
    p = at["pad"]
    for side in (-1, 1):
        ball(p + Vector((side * .22, .02, -.04)), (.19, .12, .17), m["violet"])
        ball(p + Vector((side * .32, .02, -.20)), (.095, .10, .18), m["violet"], (0, side * -.35, 0))
    box("middle", (.46, .20, .24), p + Vector((0, .02, .0)), m["violet"], None, .08, 5)
    for x, z in ((-.24, .05), (.11, -.09)):
        lathe("stick", [(.0005, .09), (.05, .085), (.065, .06), (.05, .03), (.075, 0)], m["key stone"], 28, at=p + Vector((x, -.12, z)), turned=FACING)
    for x, z, name in ((.25, .13, "yellow"), (.33, .05, "red"), (.25, -.03, "green"), (.17, .05, "blue")):
        ball(p + Vector((x, -.125, z)), (.034, .025, .034), m[name])
    box("cross", (.13, .04, .045), p + Vector((-.10, -.12, -.09)), m["gold"], None, .01)
    box("cross", (.045, .04, .13), p + Vector((-.10, -.12, -.09)), m["gold"], None, .01)
    p = at["star"]
    points = []
    for s, y in ((1, .06), (1, -.04), (.02, -.17)):
        points += [tuple(p + Vector((math.sin(k * math.pi / 5) * (.43 if k % 2 == 0 else .20) * s, y, math.cos(k * math.pi / 5) * (.43 if k % 2 == 0 else .20) * s))) for k in range(10)]
    mesh("star", points, grid(10, 3, True), m["gold"], False).modifiers.new("bevel", "BEVEL").width = .015
    p = at["system"]
    tube([p + Vector((-.24, 0, -.26)), p + Vector((.10, 0, .10))], .062, m["steel"])
    for x, z, a in ((-.28, -.30, 2.36), (.18, .19, -.78)):
        around = [p + Vector((x + .13 * math.cos(a + t), 0, z + .13 * math.sin(a + t))) for t in np.linspace(-2.3 - 1.57 * 0, 2.3, 10)]
        tube(around, .055, m["steel"])
    ball(p + Vector((-.07, -.05, -.08)), (.05, .03, .05), m["gem lit"])
    p = at["folder"]
    box("back", (.74, .05, .50), p + Vector((0, .05, .0)), m["board"], None, .04, 3)
    box("tab", (.28, .05, .14), p + Vector((-.20, .05, .28)), m["board"], None, .03, 3)
    box("sheet", (.62, .02, .46), p + Vector((.02, .0, .05)), m["paper"], None, .01, 1, (0, .04, 0))
    box("front", (.76, .05, .42), p + Vector((0, -.05, -.06)), m["violet plate"], None, .04, 3)
    ball(p + Vector((0, -.09, .02)), (.055, .035, .055), m["gold"])
    p = at["log"]
    points = [tuple(p + Vector((x + .02 * math.sin(z * 9), -.03 + .03 * math.sin(z * 5), z))) for z in np.linspace(-.30, .30, 16) for x in np.linspace(-.25, .25, 12)]
    mesh("sheet", points, grid(12, 16), m["paper"]).modifiers.new("solid", "SOLIDIFY").thickness = .02
    for z in (-.32, .32):
        lathe("roll", [(.0005, -.33), (.045, -.33), (.045, -.28), (.075, -.27), (.075, .27), (.045, .28), (.045, .33), (.0005, .33)], m["paper"], 28, at=p + Vector((0, -.04, z)), turned=(0, math.pi / 2, 0))
        for x in (-.33, .33):
            ball(p + Vector((x, -.04, z)), (.045, .05, .05), m["gold"])
    for i, wide in enumerate((.34, .28, .36, .20)):
        box("line", (wide, .01, .030), p + Vector((-.18 + wide / 2, -.085, .17 - i * .105)), m["violet"], None, 0)
    p = at["plus"]
    box("across", (.62, .16, .20), p, m["gold"], None, .05, 4)
    box("up", (.20, .165, .62), p, m["gold"], None, .05, 4)
    p = at["cross"]
    box("one", (.68, .16, .19), p, m["red"], None, .05, 4, (0, .785, 0))
    box("other", (.68, .165, .19), p, m["red"], None, .05, 4, (0, -.785, 0))
    p = at["back"]
    line = [p + Vector((.30, 0, -.26)), p + Vector((.36, 0, .02)), p + Vector((.18, 0, .20)), p + Vector((-.12, 0, .16))]
    bend = tube(line, .075, m["gold"])
    arrow = [(-.42, .13), (-.10, .36), (-.12, -.08)]
    points = [tuple(p + Vector((x * s + (1 - s) * -.21, y, z * s + (1 - s) * .14))) for s, y in ((1, .06), (1, -.06), (.55, -.13), (.01, -.13)) for x, z in arrow]
    mesh("arrow", points, grid(3, 4, True), m["gold"], False).modifiers.new("bevel", "BEVEL").width = .02


def disc_stone(m, name, size, tilt, lit):
    """A disc as the valley has them: of stone, with the swirl of the gate cut into it. `lit` is only what shines in it."""
    base = empty(name, middle(name))
    base.rotation_euler, base.scale = (math.radians(tilt), 0, 0), (size,) * 3
    if not lit:
        lathe("stone", [(.20, -.16), (.90, -.16), (.97, -.10), (.97, .05), (.93, .10), (.88, .11), (.84, .075), (.34, .075), (.31, .11), (.24, .12), (.20, .09), (.20, -.16)], m["disc stone"], 128, base)
        for r, z, thick in ((.985, -.02, .052), (.845, .10, .020), (.330, .10, .018)):
            tube([(r * math.cos(a), r * math.sin(a), z) for a in np.linspace(0, 2 * math.pi, 72, endpoint=False)], thick, m["gold"], base, True)
        own = random.Random(4)
        for i in range(12):
            a = i * math.pi / 6
            thing = crystal((.985 * math.cos(a), .985 * math.sin(a), -.02), (0, 0, 0), .16, .070, i, m["gold"])
            thing.parent, thing.rotation_euler = base, (0, math.pi / 2, a)
        for i in range(7):
            # Chips where it was knocked against something.
            a, r = own.uniform(0, 6.28), own.uniform(.45, .90)
            ball((r * math.cos(a), r * math.sin(a), .09), (own.uniform(.02, .045), own.uniform(.012, .025), .014), m["crack"], (0, 0, a), base, 12)
    glow = m["stone glow"] if lit else m["crack"]
    for arm in range(5):
        points = []
        for i in range(26):
            t = i / 25
            a = arm * 2 * math.pi / 5 + 2.35 * t
            points.append((( .37 + .43 * t) * math.cos(a), (.37 + .43 * t) * math.sin(a), .076))
        line = tube(points, .040 if lit else .046, glow, base)
        for i, p in enumerate(line.data.splines[0].bezier_points):
            p.radius = .35 + 1.15 * math.sin(math.pi * min(1, .12 + .88 * i / 25)) ** .8
    lathe("eye", [(.285, .10), (.275, .128), (.245, .128), (.235, .10)], glow, 64, base)


def make_stones(m):
    for name, size, tilt in (("stone", 1.74, 82), ("small stone", .86, 50)):
        disc_stone(m, name, size, tilt, False)
        disc_stone(m, f"{name} light", size, tilt, True)


def materials():
    m = {"gold": painted("gold", (.52, .19, .05), (.95, .55, .10), (1.0, .86, .36), 5, .30, .2, .6, .25), "gold horn": painted("gold horn", (.55, .20, .05), (.95, .54, .12), (1.0, .84, .38), 5, .34, .3, .7, .3),
         "cream horn": painted("cream horn", (.42, .22, .14), (.88, .62, .34), (1.0, .88, .60), 5, .42, .3, .6, .3), "horn": painted("horn", (.62, .24, .05), (.98, .60, .14), (1.0, .86, .42), 4, .4),
         "horn dark": painted("horn dark", (.030, .014, .055), (.085, .040, .130), (.19, .10, .26), 5, .5, .3, .4, .3), "violet": painted("violet", (.13, .03, .28), (.32, .10, .55), (.58, .28, .82), 5, .42),
         "violet plate": painted("violet plate", (.050, .016, .110), (.150, .050, .270), (.32, .13, .48), 4, .5, .4, .5, .4), "leaf": painted("leaf", (.03, .16, .03), (.10, .40, .05), (.42, .72, .12), 5, .5),
         "board": timber("board", (.17, .055, .045), (.42, .165, .070), (.78, .38, .15), 5), "steel": painted("steel", (.13, .13, .22), (.30, .31, .45), (.70, .74, .88), 6, .28, .3, .8),
         "key stone": painted("key stone", (.075, .055, .115), (.20, .155, .26), (.42, .34, .48), 6, .6), "key face": painted("key face", (.40, .33, .42), (.70, .60, .66), (.95, .88, .86), 5, .5, .2, .5),
         "button white": plain("button white", (.90, .88, .92), .16, 0, .12, 6, .05), "paper": painted("paper", (.62, .42, .22), (.90, .72, .44), (1.0, .90, .66), 5, .8),
         "ribbon": painted("ribbon", (.14, .02, .24), (.36, .07, .50), (.64, .24, .78), 3, .55, .5, .7, .3, 0), "ribbon dark": painted("ribbon dark", (.07, .01, .14), (.18, .03, .28), (.34, .10, .44), 3, .6, .5, .5, .3, 0),
         "block": painted("block", (.060, .010, .170), (.180, .045, .400), (.38, .15, .66), 2.5, .34, .2, .7), "skin": plain("skin", (.06, .02, .18), .6), "cream": plain("cream", (.98, .88, .62), .4, 0, .1),
         "straw": plain("straw", (.86, .58, .16), .8), "twig": plain("twig", (.40, .20, .07), .85), "gem dead": plain("gem dead", (.085, .055, .125), .22, 0, .4, 9, .1),
         **{name: plain(name, colour, .30, 0, .2, 7, .1) for name, colour in (("red", (.85, .05, .06)), ("yellow", (1.0, .70, .06)), ("green", (.10, .62, .10)), ("blue", (.05, .28, .92)), ("violet dot", (.45, .10, .80)))}}
    # The face of the letters: gold that is darker below.
    face = Material("letter")
    z = face.n("SeparateXYZ", v0=face.n("TexCoord").outputs["Generated"]).outputs[1]
    tone = face.ramp(face.math("ADD", z, face.math("MULTIPLY", face.math("SUBTRACT", face.noise(2.2, 3, .5), .5), .30)), [(.12, (.90, .26, .04)), (.42, (1.0, .56, .08)), (.68, (1.0, .84, .26)), (.95, (1.0, .97, .66))])
    m["letter"] = face.finish(dabs(face, tone, 5, .25), .26, .1, face.bump(face.noise(6, 3, .5), .12, .02), .5, Coat_Weight=.6, Coat_Roughness=.12)
    for name, base, light in (("gem lit", (.80, .10, 1.0), .55), ("gem white", (.85, .95, 1.0), .5), ("prism", (.20, .70, 1.0), .35)):
        gem = Material(name)
        facing = gem.n("LayerWeight", i_Blend=.4).outputs["Facing"]
        colour = gem.mix(facing, tuple(min(1, c + .25) for c in base), tuple(c * .55 for c in base))
        if name == "prism":
            normal = gem.n("SeparateXYZ", v0=gem.n("NewGeometry").outputs["Normal"]).outputs
            colour = gem.ramp(gem.math("ADD", gem.math("MULTIPLY", normal[0], .42), gem.math("ADD", gem.math("MULTIPLY", normal[2], .30), .5)), [(.1, (.95, .12, .30)), (.35, (1.0, .66, .10)), (.55, (.20, .85, .30)), (.75, (.10, .52, 1.0)), (.95, (.62, .20, 1.0))])
        m[name] = gem.finish(colour, .06, 0, None, .9, Transmission_Weight=.25, IOR=1.5, Emission_Color=colour, Emission_Strength=light, Coat_Weight=1.0, Coat_Roughness=.04)
    m["disc stone"] = painted("disc stone", (.13, .085, .16), (.40, .31, .40), (.78, .67, .66), 3.2, .62, .3, .55, .6)
    m["stone glow"] = glowing("stone glow", "sun", (1, 1, 1), 1.0)
    portal = Material("portal")
    at = portal.n("TexCoord").outputs["Object"]
    x, y, _ = portal.n("SeparateXYZ", v0=at).outputs
    away = portal.n("VectorMath", operation="LENGTH", v0=at).outputs[1]
    arm = portal.math("SINE", portal.math("ADD", portal.math("MULTIPLY", portal.math("ARCTAN2", y, x), 3), portal.math("MULTIPLY", away, 26)))
    colour = portal.ramp(portal.math("ADD", portal.math("MULTIPLY", arm, .25), portal.math("SUBTRACT", .75, portal.math("MULTIPLY", away, 1.8))), [(.1, (.0, .10, .20)), (.5, (.02, .60, .70)), (.95, (.75, 1.0, 1.0))])
    m["portal"] = portal.finish(colour, .4, 0, None, .3, Emission_Color=colour, Emission_Strength=1.1)
    m["crack"] = plain("crack", (.02, .006, .03), .9, 0, 0)
    disc = Material("disc")
    x, y, _ = disc.n("SeparateXYZ", v0=disc.n("TexCoord").outputs["Object"]).outputs
    wedge = disc.math("ABSOLUTE", disc.math("SINE", disc.math("ADD", disc.math("ARCTAN2", y, x), .9)))
    colour = disc.ramp(wedge, [(0, (1.0, .98, 1.0)), (.16, (.62, .82, 1.0)), (.32, (.45, .85, .62)), (.48, (.92, .72, .35)), (.64, (.80, .42, .82)), (1, (.42, .36, .62))])
    m["disc"] = disc.finish(colour, .24, .25, None, .7, Coat_Weight=.8)
    dusk = Material("dusk")
    z = dusk.n("SeparateXYZ", v0=dusk.n("TexCoord").outputs["Generated"]).outputs[2]
    colour = dusk.ramp(z, [(.1, (1.0, .55, .32)), (.5, (.72, .28, .66)), (1, (.20, .12, .60))])
    m["dusk"] = dusk.finish(colour, .8, 0, None, .1, Emission_Color=colour, Emission_Strength=.35)
    egg = Material("egg")
    at = egg.n("TexCoord").outputs["Object"]
    spots = egg.n("TexVoronoi", i_Vector=at, i_Scale=5.4, i_Randomness=.8).outputs["Distance"]
    colour = egg.ramp(egg.noise(4, 4, .6, at, .8), [(.36, (.06, .02, .24)), (.52, (.15, .05, .55)), (.70, (.40, .22, .90))])
    colour = egg.mix(egg.spread(spots, .24, .30, .75, 0), colour, (.04, .014, .16))
    colour = egg.mix(egg.spread(spots, .20, .24, 1, 0), colour, (1.0, .74, .20))
    m["egg"] = egg.finish(shaded(egg, colour, (.06, .02, .24), (.4, .22, .9), .1, .3), .26, 0, None, .6, Coat_Weight=.6, Coat_Roughness=.12)
    scales = Material("scales")
    tone, grain = scales.n("Attribute", attribute_name="vein").outputs["Fac"], scales.noise(9, 4, .6)
    colour = scales.ramp(tone, [(0, (.050, .010, .20)), (.45, (.14, .030, .46)), (.8, (.28, .085, .74)), (1, (.52, .25, .95))])
    across, down = scales.n("SeparateXYZ", v0=scales.n("TexCoord").outputs["UV"]).outputs[:2]
    off = scales.math("ABSOLUTE", scales.math("SUBTRACT", across, .5))
    colour = scales.mix(scales.spread(down, .25, .62, .85, 0), colour, (.030, .004, .13))
    colour = scales.mix(scales.spread(scales.math("ADD", down, scales.math("MULTIPLY", scales.math("MULTIPLY", off, off), .9)), .84, .97, 0, .70), colour, (.80, .46, 1.0))
    colour = scales.mix(scales.math("MULTIPLY", scales.spread(off, .02, .09, .40, 0), scales.spread(down, .45, .75)), colour, (.72, .40, 1.0))
    m["scales"] = scales.finish(colour, .28, 0, scales.bump(grain, .2, .01), .6, Coat_Weight=.5, Coat_Roughness=.18)
    fin = Material("fin")
    out = fin.n("SeparateXYZ", v0=fin.n("TexCoord").outputs["UV"]).outputs[1]
    colour = dabs(fin, fin.ramp(out, [(0, (.34, .05, .42)), (.45, (.85, .16, .30)), (1, (1.0, .55, .12))]), 3, .4)
    m["fin"] = fin.finish(colour, .4, 0, fin.bump(fin.noise(8, 4, .6), .3, .02), .5)
    return m


def light(at):
    lamp("SUN", (6, -12, 9), (1.0, .82, .60), 2.5, .08, (0, 0, 0))
    lamp("SUN", (-8, -7, 3), (.62, .50, 1.0), 1.1, .3, (0, 0, 0))
    lamp("SUN", (-4, 9, 8), (1.0, .55, .80), 1.6, .2, (0, 0, 0))


def make_panel():
    """The leather behind the pages: dark, with spirals pressed into it."""
    m = Material("leather")
    at = m.place()
    broad, fine = m.noise(.45, 4, .55, at, .8), m.noise(9, 5, .62, at)
    pores = m.n("TexVoronoi", feature="DISTANCE_TO_EDGE", i_Vector=at, i_Scale=16).outputs["Distance"]
    colour = dabs(m, m.ramp(broad, [(.34, (.020, .007, .038)), (.50, (.048, .019, .078)), (.66, (.092, .040, .130))]), 1.3, .5)
    raised = m.n("Attribute", attribute_name="vein").outputs["Fac"]
    colour = m.mix(m.math("MULTIPLY", raised, .40), colour, (.130, .055, .180))
    height = m.math("ADD", m.math("MULTIPLY", raised, .9), m.math("ADD", m.math("MULTIPLY", fine, .12), m.math("MULTIPLY", m.spread(pores, 0, .12), .10)))
    material = m.finish(colour, .55, 0, m.bump(height, .55, .10), .35)
    across, down = 640, 480
    x, z = np.meshgrid(np.linspace(0, 12.8, across), np.linspace(0, 9.6, down))
    raised = np.zeros_like(x)
    own = random.Random(12)
    # Curls of two sizes, in rows that are shifted; the pattern goes on over the edges.
    for row in range(5):
        for column in range(7):
            cx, cz, size, side = (column + row % 2 * .5) * 12.8 / 7, row * 9.6 / 5 + .96, own.uniform(.55, .72), own.choice((-1, 1))
            for dx in (-12.8, 0, 12.8):
                for dz in (-9.6, 0, 9.6):
                    ox, oz = (x - cx - dx) * side, z - cz - dz
                    r, a = np.hypot(ox, oz), np.arctan2(oz, ox)
                    if r.min() > size * 1.3:
                        continue
                    turn = (r / size * 2.3 - (a / (2 * np.pi))) % 1
                    line = np.exp(-((np.minimum(turn, 1 - turn)) / .16) ** 2) * np.clip((size - r) / (.12 * size), 0, 1) * np.clip(r / (.10 * size), 0, 1)
                    raised = np.maximum(raised, line)
    points = np.stack([x, 0 * x, -z], -1).reshape(-1, 3)
    mesh("leather", points, grid(across, down)[:, ::-1], material, vein=raised.ravel())


def main():
    size = SHEET if MODE == "kit" else (1280, 960)
    scene = start((int(size[0] * 1.5), int(size[1] * 1.5)), int(os.environ.get("HT_ART_PERCENT", 100)), 128)
    if MODE == "kit":
        worn.update(edge=.022, corner=.30)
        m = materials()
        make_emblem(m)
        make_parts(m)
        make_eggs(m)
        make_icons(m)
        make_stones(m)
        for i in range(GEM_FRAMES):
            cut_gem(middle(f"gem {i}") + Vector((0, 0, .06)), .30, m["gem lit"], i / GEM_FRAMES * math.pi / 3, 1.0)
        with open(os.path.join(WORK, "kit.json"), "w", encoding="ascii") as file:
            json.dump({"size": SHEET, "parts": PLACES}, file)
        light(None)
    else:
        make_panel()
        lamp("AREA", (-3, -5, 4), (1.0, .86, .80), 900, 5, (6, 0, -5))
        lamp("SUN", (8, -10, 6), (.75, .62, 1.0), 1.4, .4, (0, 0, 0))
    view = bpy.data.cameras.new("camera")
    view.type, view.ortho_scale = "ORTHO", max(size) / 100
    camera = scene.camera = link(bpy.data.objects.new("camera", view))
    camera.location, camera.rotation_euler = (size[0] / 200, -30, -size[1] / 200), (math.pi / 2, 0, 0)
    light_only(scene, ((.42, .36, .62), .42), "sun")
    render(scene, WORK, MODE)


main()
