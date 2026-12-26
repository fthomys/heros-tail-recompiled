"""The valley behind the launcher as a 3D scene, all of it made by this script. Blender runs it:

    blender -b -P tools/launcher_scene.py -- WORK awake GROUP...      in the light of each of these groups
    ... WORK withered GROUP...      the same valley as the enemy left it
    ... WORK locked                 the part with the gate, awake, with the dark crystals still in it
    ... WORK marks                  what is where: colours, normals, depth, things, what the wind moves
    ... WORK look awake|withered [SCALE [L T R B]]  to try things: all lights at once, or this part of it

GROUP is one of sun, gate, glow and crystal. The gate shines white: the launcher gives its light the colour of the
disc that is chosen, so there can be any number of them. tools/launcher_art.py calls it and turns the results into
assets/launcher/. The style is close to the game's, but every shape and colour here is made by this script:
nothing comes from the game.
"""

import json
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy
import numpy as np
from mathutils import Euler, Matrix, Vector, noise

from launcher_shapes import (FACING, Material, bark_material, ball, box, broad_leaf, crop, crystal, curl, dabs, empty, fractal, glowing, grid, horn, lamp, lathe,
                             leaf_green, light_only, link, many, mesh, mushroom, painted, plain, put, render, rocky, shaded, shaggy, spline, start, strips, timber,
                             tube, tufts, velvet)

ARGUMENTS = sys.argv[sys.argv.index("--") + 1:]
WORK, MODE, REST = ARGUMENTS[0], ARGUMENTS[1], ARGUMENTS[2:]
WITHERED = "withered" in (MODE, *REST[:1])
STAGE, SIZE = (1920, 1080), (2560, 1440)
EYE, LOOK, LENS = Vector((0, -12.4, 3.55)), Vector((.4, 6, 3.35)), 27
GATE, NEST, GATE_SIZE = Vector((4.35, 5.6, 0)), Vector((6.55, -.35, 0)), 1.20
THINGS = ("gate", "nest")
EYES, EYE_REACH = 20, (.190, .130, .215)    # the numbers of the hatchling's eyes begin here
EGG_H, EGG_R = 1.85, .72

eyes, written = [], []


class Numbered:
    """What is made inside belongs to this thing, which can be pointed at."""

    def __init__(self, name):
        self.number = THINGS.index(name) + 1

    def __enter__(self):
        self.before = set(bpy.data.objects)

    def __exit__(self, *_):
        for thing in set(bpy.data.objects) - self.before:
            thing.pass_index = thing.get("number", self.number)


def rim(x):
    """Where the terrace ends towards the player."""
    x = np.asarray(x, float)
    return -2.85 + .34 * np.sin(x * .62 + 1) + np.clip((x - 4.6) / 8.5, 0, 2) ** 1.6 * 6.5


def lawn(x, y):
    """How high the ground is: it swells around the gate and the nest and rises to the left."""
    x, y = np.asarray(x, float), np.asarray(y, float)
    z = .10 * np.sin(x * .8 + .4) * np.cos(y * .6) + .045 * (y + 3)
    for at, r, h in ((GATE, 4.2, .50), (NEST, 1.5, .10)):
        z = z + h * np.exp(-(((x - at.x) / r) ** 2 + ((y - at.y) / (r * .8)) ** 2))
    z = z + 1.5 * np.clip((-x - 6.5) / 7, 0, 1) ** 1.6 * np.clip((y + 1) / 9, 0, 1)
    return z - 1.8 * np.clip((y - 15) / 14, 0, 1) ** 1.5


def ground(x, y):
    """How high the ground is at one place."""
    return float(lawn(x, y))


def light_gem(at, size, material, parent=None):
    """A long cut stone with a point above and below."""
    sides, points = 6, []
    for r, z in ((.001, -1.25), (.50, -.45), (.62, .10), (.40, .72), (.001, 1.05)):
        for k in range(sides):
            a = 2 * math.pi * (k + .25) / sides
            points.append((r * math.cos(a) * size, r * math.sin(a) * size, z * size))
    thing = mesh("gem", points, grid(sides, 5, True), material, False, parent=parent)
    bevel = thing.modifiers.new("bevel", "BEVEL")
    bevel.width, bevel.segments = size * .03, 2
    thing.location = at
    return thing


def make_trunk(m, at, trunk, bark, seed, root):
    """`trunk` are points from the ground up, each with its thickness."""
    steps, down, points = 72, 100, []
    line = spline([Vector(p[:3]) for p in trunk], down)
    thick = spline([Vector((p[3], 0, 0)) for p in trunk], down)
    for i in range(down):
        up = i / (down - 1)
        foot = math.exp(-up * 9) * root
        for j in range(steps):
            a = 2 * math.pi * j / steps
            flutes = 1 + .13 * math.cos(a * 6 + up * 7 + seed) + .06 * math.cos(a * 11 - up * 5) + foot * (.45 + .85 * max(0, math.cos(a * 4 + seed)) ** 2)
            bump = 1 + .10 * noise.noise(Vector((math.cos(a) * 1.4, math.sin(a) * 1.4, up * 6 + seed)))
            points.append(tuple(at + line[i] + Vector((math.cos(a), math.sin(a), 0)) * thick[i].x * flutes * bump))
    mesh("trunk", points, grid(steps, down, True), bark)


def velvet_tree(m, at, trunk, crown, wide, high, colour, bark, seed, root=1.0, fringe=1.0):
    """A twisted trunk and a crown like a velvet cap, with fringes where it ends and small stars of blossom."""
    own, at = random.Random(seed), Vector(at)
    make_trunk(m, at, trunk, bark, seed, root)
    crown = at + Vector(crown)
    leaves, velvet = m[f"leaves {colour}"], m[f"velvet {colour}"]

    def reach(a, t):
        low = max(0, math.sin(t)) ** .82
        lumps = 1 + .085 * math.sin(a * 3 + seed) + .055 * math.sin(a * 5 - seed * 2 + t * 2) + .05 * noise.noise(Vector((math.cos(a) * 1.6, math.sin(a) * 1.6, t * 1.6 + seed)))
        return wide * low * lumps

    around, rings, points = 110, 46, []
    for i in range(rings):
        t = i / (rings - 1) * math.pi * .60
        for j in range(around):
            a = 2 * math.pi * j / around
            r = reach(a, t)
            points.append((math.cos(a) * r, math.sin(a) * r, math.cos(t) * high * (1 + .06 * math.sin(a * 2 + seed))))
    dome_ = mesh("crown", points, grid(around, rings, True), velvet)
    dome_.location = crown
    places = []
    for ring_, (t, long, share) in enumerate(((.80, .46, 1.2), (.88, .62, 1.3), (.95, .84, 1.4), (1.02, 1.12, 1.5), (1.09, 1.0, 1.2))):
        t *= math.pi / 2
        count = int(30 * wide * share)
        for j in range(count):
            a, up = 2 * math.pi * (j + own.random()) / count, t + own.uniform(-.09, .05)
            r = reach(a, up) * (1.0 - .02 * ring_)
            begin = crown + Vector((math.cos(a) * r, math.sin(a) * r, math.cos(up) * high * (1 + .06 * math.sin(a * 2 + seed))))
            wave = .72 + .28 * math.sin(a * 7 + seed) + own.uniform(-.18, .18)
            places.append((begin, Vector((math.cos(a), math.sin(a), 0)), max(.18, long * wave * high * .62 * fringe), own.uniform(.05, .75)))
    strips(places, leaves, seed, .050 * wide + .035)
    # Small stars of blossom lie on it.
    star = [(0, 0, .03)] + [(.11 * (1 if k % 2 else .40) * math.cos(k * math.pi / 5), .11 * (1 if k % 2 else .40) * math.sin(k * math.pi / 5), .0) for k in range(10)]
    if not WITHERED:
        spots = []
        for _ in range(int(12 * wide)):
            a, t = own.uniform(0, 2 * math.pi), own.uniform(.25, 1.25)
            r = reach(a, t)
            out = Vector((math.cos(a) * math.sin(t), math.sin(a) * math.sin(t), math.cos(t) * 1.2)).normalized()
            spots.append((tuple(crown + Vector((math.cos(a) * r, math.sin(a) * r, math.cos(t) * high)) + out * .03), tuple(out.to_track_quat("Z", "Y").to_euler())))
        many("stars", (star, [(0, k + 1, (k + 1) % 10 + 1, (k + 1) % 10 + 1) for k in range(10)]), spots, m[f"star {colour}"])


def dead_tree(m, at, size, seed):
    """A bare tree: a trunk that forks a few times."""
    own = random.Random(seed)

    def grow(start, heading, long, thick, depth):
        points, p = [start], start
        for _ in range(4):
            heading = (heading + Vector((own.uniform(-.28, .28), own.uniform(-.2, .2), own.uniform(-.05, .18)))).normalized()
            p = p + heading * long / 4
            points.append(p)
        limb = tube(points, thick, m["bark"])
        for i, bend in enumerate(limb.data.splines[0].bezier_points):
            bend.radius = 1 - .11 * i
        if depth:
            for _ in range(own.choice((2, 3))):
                grow(points[-1 if own.random() < .6 else 3], (heading + Vector((own.uniform(-.9, .9), own.uniform(-.5, .5), own.uniform(-.1, .5)))).normalized(), long * own.uniform(.55, .8), thick * .58, depth - 1)

    grow(Vector((at[0], at[1], at[2] - .2)), Vector((own.uniform(-.1, .1), 0, 1)), 2.6 * size, .34 * size, 3)


def horn_gate(m, at, size, turn, seed):
    """Two dragon horns on carved drums, with a gem between their tips."""
    base = empty("gate", (at.x, at.y, ground(at.x, at.y) - .05), turn)
    base.scale = (size,) * 3
    own = random.Random(seed)
    inner = []
    for side in (-1, 1):
        control = [(side * 1.85, 0, -.3, .60), (side * 2.30, 0, .9, .60), (side * 2.52, 0, 2.3, .52), (side * 2.10, 0, 3.75, .44), (side * 1.28, 0, 4.85, .34),
                   (side * .66, 0, 5.55, .25), (side * .52, -.04, 6.15, .16), (side * .84, -.10, 6.75, .05)]
        thing, line, thick = horn(control, 17, m["gate horn"], base)
        inner.append([p - Vector((side * t.x * .55, 0, 0)) for p, t in zip(line, thick)])
        # The horn stands in a carved drum with golden bands.
        drum = [(1.06, -.4), (1.10, .10), (1.00, .22), (.90, .30), (.88, .78), (.98, .88), (1.04, .98), (1.00, 1.10), (.80, 1.16), (.55, 1.20)]
        lathe("drum", drum, m["stone"], 64, base, (side * 2.02, 0, 0))
        for z, r in ((.26, .985), (.86, .985)):
            lathe("band", [(r - .06, z - .07), (r + .035, z - .06), (r + .05, z), (r + .035, z + .06), (r - .06, z + .07)], m["gold"], 64, base, (side * 2.02, 0, 0))
        for turn_ in (-1.95, -1.19):
            c = Vector((side * 2.02 + math.cos(turn_) * .915, math.sin(turn_) * .915, .56))
            flat = Vector((-math.sin(turn_), math.cos(turn_), 0))
            points = [c + flat * (math.cos(i * .55) * .20 * (1 - i / 17)) + Vector((0, 0, math.sin(i * .55) * .20 * (1 - i / 17))) for i in range(16)]
            tube(points, .028, m["sign"], base)
    # What fills the gate: its place is in the marks, the launcher draws the light.
    rows, across, points = len(inner[0]), 24, []
    use = [i for i in range(rows) if inner[0][i].z > .10 and inner[0][i].z < 5.95]
    for i in use:
        a, b = inner[0][i], inner[1][i]
        for k in range(across):
            points.append(tuple(a.lerp(b, k / (across - 1))))
    hole = Material("hole")
    hole.finish((0, 0, 0), 1, specular=0)
    hole.n("OutputAOV", aov_name="marks", v0=(0, 0, 1))
    mesh("hole", points, grid(across, len(use)), hole.material, parent=base)
    light_gem((0, -.05, 6.35), .50, m["gem lit" if not WITHERED else "gem dead"], base)
    for reach, high in ((3.35, .16), (2.75, .36)):
        steps, points = 160, []
        for r, z in ((reach, -.5), (reach, high - .08), (reach - .025, high - .025), (reach - .09, high), (reach * .6, high), (.01, high)):
            for k in range(steps):
                a = 2 * math.pi * k / steps
                worn = 1 + .025 * noise.noise(Vector((math.cos(a) * 3 + seed, math.sin(a) * 3, high * 9))) + .012 * noise.noise(Vector((math.cos(a) * 14, math.sin(a) * 14, high)))
                points.append((r * worn * 1.12 * math.cos(a), -.15 + r * worn * .72 * math.sin(a), z + .015 * noise.noise(Vector((math.cos(a) * 6, math.sin(a) * 6, z)))))
        mesh("step", points, grid(steps, 6, True), m["slab"], parent=base)
    if not WITHERED:
        # A shoot winds up one of the horns.
        side = own.choice((-1, 1))
        line = spline([Vector((side * 1.85, 0, -.1)), Vector((side * 2.32, 0, 1.2)), Vector((side * 2.52, 0, 2.3)), Vector((side * 2.12, 0, 3.75)), Vector((side * 1.30, 0, 4.85))], 60)
        path = [p + Vector((math.cos(i * .42) * .66 * (1 - i / 130), math.sin(i * .42) * .66 * (1 - i / 130), 0)) for i, p in enumerate(line)]
        vine = tube(path[::2], .055, m["shoot"], base)
        leaf = broad_leaf("leaf", m["vine leaf"], 3, .42, .42, .5)
        for i in range(3, 58, 3):
            thing = put(leaf, path[i], (own.uniform(-.5, .5), own.uniform(-.6, .3), math.atan2(math.sin(i * .42), math.cos(i * .42)) + own.uniform(-.5, .5)), own.uniform(.8, 1.35))
            thing.parent = base
    if not WITHERED:
        world = Matrix.Translation(base.location) @ base.rotation_euler.to_matrix().to_4x4() @ Matrix.Scale(size, 4)
        lamp("AREA", world @ Vector((0, -.6, 2.6)), (1, 1, 1), 420 * size * size, 3.4 * size, world @ Vector((0, -8, .5)), "gate")
    return base


def dark_crystals(m, at, size, seed):
    """What the enemy put into the gate. In the withered valley dark shoots crawl away from it."""
    own = random.Random(seed)
    base = Vector((at.x, at.y - .4 * size, ground(at.x, at.y)))
    for i, (x, y, lean_x, lean_y, long, thick) in enumerate(((0, 0, .04, .05, 5.3, .98), (-1.15, -.25, .10, -.34, 3.9, .72), (1.20, -.20, .06, .36, 4.2, .74), (-.55, -.85, .34, -.14, 2.9, .60),
                                                             (.62, -.95, .38, .18, 2.5, .56), (-1.75, -.75, .30, -.62, 2.2, .46), (1.85, -.75, .30, .66, 2.4, .48), (.05, -1.35, .62, .02, 1.7, .42))):
        crystal(base + Vector((x, y, -.15)) * size, (lean_x, lean_y, own.uniform(0, 6)), long * size, thick * size, seed * 17 + i, m["dark crystal"])
    for i in range(9):
        a, r = own.uniform(-math.pi, 0), own.uniform(2.2, 3.6)
        crystal(base + Vector((math.cos(a) * r, math.sin(a) * r * .7 - .2, -.1)) * size, (own.uniform(-.7, .7), own.uniform(-.7, .7), 0), own.uniform(.5, 1.2) * size, own.uniform(.12, .22) * size, seed * 31 + i, m["dark crystal"])
    lamp("POINT", base + Vector((0, -2.2, 1.2)) * size, (1.0, .10, .75), 340 * size * size, .6, group="crystal")
    for i in range(13 if WITHERED else 0):
        a = -math.pi * (i + own.uniform(.1, .9)) / 13
        at_, heading, points = Vector((base.x + math.cos(a) * 1.7 * size, base.y + math.sin(a) * 1.2 * size, 0)), a, []
        for step in range(14):
            points.append(Vector((at_.x, at_.y, ground(at_.x, at_.y) + .06 + .16 * abs(math.sin(step * 1.1 + i)) * (1 - step / 16))))
            heading += own.uniform(-.55, .55)
            at_ += Vector((math.cos(heading), math.sin(heading) * .8, 0)) * .52 * size
            if at_.y < rim(at_.x) + .3:
                break
        if len(points) > 3:
            root = tube(points, .115 * size, m["dark shoot"])
            for k, p in enumerate(root.data.splines[0].bezier_points):
                p.radius = 1.25 - 1.1 * k / len(points)
            for k in range(1, len(points) - 1, 2):
                thorn = lathe("thorn", [(.045, 0), (.02, .12), (.0005, .24)], m["dark shoot"], 8, at=points[k], turned=(own.uniform(-.9, .9), own.uniform(-.9, .9), 0))
                thorn.scale = (size,) * 3


def signpost(m, at, turn, size):
    """A small board on a post; the launcher writes on it."""
    base = empty("signpost", (at[0], at[1], ground(at[0], at[1]) - .1), turn)
    base.scale = (size,) * 3
    post = tube([(0, .06, 0), (.04, .06, .6), (-.03, .06, 1.25), (.02, .06, 1.62)], .085, m["sign wood"], base)
    across, down, points = 60, 16, []
    for row in range(down):
        for step in range(across):
            t, v = step / (across - 1), row / (down - 1)
            edge = min(t, 1 - t) * 1.9
            z = 1.22 + (v - .5) * (.62 + .05 * math.sin(t * 9)) + .03 * math.sin(t * 14) * (v - .5)
            points.append(((t - .5) * 1.9 + .035 * math.sin(v * 9), -.05 + .05 * max(0, 1 - min(edge, min(v, 1 - v) * .62) / .06) ** 2 + .014 * noise.noise(Vector((t * 3, v * 5, turn))), z))
    board = mesh("board", points, grid(across, down), m["sign wood"], parent=base)
    solid = board.modifiers.new("solid", "SOLIDIFY")
    solid.thickness, solid.offset = .10, -1
    for x in (-.78, .78):
        lathe("nail", [(0, .05), (.035, .045), (.05, .02), (.055, 0)], m["gold"], 20, base, (x, -.05, 1.22), turned=FACING)
    written.extend((base, [(x, -.075, 1.22 + z) for z in (.21, -.21) for x in (-.74, .74)]))
    return base


def terrace(m):
    across, down = 420, 330
    x, t = np.meshgrid(np.linspace(-22, 24, across), np.linspace(0, 1, down) ** 1.5)
    y = rim(x) + .12 + t * (34 - rim(x))
    z = lawn(x, y) + .04 * fractal(np.stack([x.ravel(), y.ravel(), 0 * x.ravel()], -1), .8, 3, 9).reshape(x.shape)
    mesh("lawn", np.stack([x, y, z], -1).reshape(-1, 3), grid(across, down), m["lawn"])
    # The face of the terrace, its rolled edge and the grass that hangs over it.
    own, xs = random.Random(3), np.linspace(-15, 17, 420)
    line = [Vector((float(a), float(rim(a)), 0)) for a in xs]
    points, tone, edge, down = [], [], [], 40
    outs = []
    for i, p in enumerate(line):
        ahead = (line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]).normalized()
        outs.append(Vector((ahead.y, -ahead.x, 0)))
    for row in range(down):
        up = row / (down - 1)
        for i, p in enumerate(line):
            top = ground(p.x, p.y) - .05
            bump = .34 * noise.noise(Vector((p.x * .9, 2, up * 1.1))) + .16 * noise.noise(Vector((p.x * 2.6, 5, up * 2.4))) + .45 * math.sin(up * math.pi) * .4 - .35 * (1 - up)
            points.append(tuple(p + outs[i] * bump + Vector((0, 0, -3.4 + (top + 3.4) * up))))
    mesh("face", points, grid(len(line), down), m["earth"])
    points, rolls = [], 12
    for i, p in enumerate(line):
        thick = .20 * (1 + .4 * noise.noise(p * .8))
        for k in range(rolls):
            a = math.pi * (-.40 + 1.15 * k / (rolls - 1))
            points.append(tuple(p + outs[i] * (math.cos(a) * thick * 1.2 + .06) + Vector((0, 0, ground(p.x, p.y) - .06 + math.sin(a) * thick))))
            tone.append(.35 + .4 * k / rolls)
    mesh("roll", points, grid(rolls, len(line)), m["mop"], vein=tone)
    places = []
    for i, p in enumerate(line):
        for row in range(3):
            if own.random() < (.92 if not WITHERED else .55):
                places.append((p + outs[i] * (.10 + .07 * row) + Vector((own.uniform(-.06, .06), own.uniform(-.05, .05), ground(p.x, p.y) + (.16, .06, -.08)[row])), outs[i], own.uniform(.35, .85) * (1 + .45 * (row == 2)), own.uniform(.10, .85)))
    strips(places, m["mop"], 9, .055)
    # What lies below: dark, with some boulders.
    x, y = np.meshgrid(np.linspace(-22, 24, 120), np.linspace(-13, 6, 60))
    mesh("below", np.stack([x, y, -2.6 + .3 * np.sin(x * .7) * np.cos(y * .9)], -1).reshape(-1, 3), grid(120, 60), m["lawn"])


def make_cliff(m, line, high, seed, mop=1.0):
    """A wall of rock along a line on the ground, with a thick cap of grass that hangs over its edge."""
    own, across, down = random.Random(seed), 60 * (len(line) - 1), 60
    line = [Vector((x, y, 0)) for x, y in line]

    def at(t):
        t = min(max(t, 0), 1) * (len(line) - 1)
        i = min(int(t), len(line) - 2)
        a, b, c, d = line[max(i - 1, 0)], line[i], line[i + 1], line[min(i + 2, len(line) - 1)]
        f = t - i
        return .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f * f + (3 * b - a - 3 * c + d) * f ** 3)

    points, rim = [], []
    for row in range(down):
        up = row / (down - 1)
        for step in range(across):
            t = step / (across - 1)
            here, ahead = at(t), (at(t + .004) - at(t - .004)).normalized()
            out = Vector((ahead.y, -ahead.x, 0))
            top = high * (1 + .13 * noise.noise(Vector((t * 5, seed, 0))))
            flutes = .30 * noise.noise(Vector((t * 13, seed, up * .8))) + .16 * noise.noise(Vector((t * 34, seed, up * 1.4))) + .10 * noise.noise(Vector((t * 9, seed + 4, up * 7)))
            belly = .55 * math.sin(up * math.pi) ** .8 - .75 * up ** 2 + .55 * (1 - up) ** 3
            place = here + out * (flutes + belly) + Vector((0, 0, -.8 + (top + .8) * up))
            points.append(tuple(place))
            if row == down - 1:
                rim.append((place, out))
    mesh("cliff", points, grid(across, down), m["cliff"])
    # The cap: a roll of grass along the rim that goes on backwards as a meadow.
    points, tone, rolls = [], [], 16
    for place, out in rim:
        thick = .34 * mop * (1 + .4 * noise.noise(place * .9))
        for k in range(rolls):
            f = k / (rolls - 1)
            if f < .5:
                a = math.pi * (-.35 + f * 2 * .85)
                points.append(tuple(place + out * (math.cos(a) * thick * 1.25 + .05) + Vector((0, 0, math.sin(a) * thick + .10))))
            else:
                back = (f - .5) * 2
                points.append(tuple(place + out * (-back * 7 * mop) + Vector((0, 0, thick + .10 + back * .9 + .25 * noise.noise(place * .5 + out * (back * 4))))))
            tone.append(.35 + .4 * min(1, f * 2))
    faces = grid(rolls, len(rim))
    mesh("cap", points, faces, m["mop"], vein=tone)
    places = []
    for place, out in rim:
        for row in range(3):
            if own.random() < .62:
                lift = (.36, .22, .02)[row] * mop
                places.append((place + out * (.18 + .10 * row) * mop + Vector((own.uniform(-.1, .1), own.uniform(-.1, .1), lift)), out, own.uniform(.55, 1.35) * mop * (1 + .5 * (row == 2)), own.uniform(.10, .85)))
    strips(places, m["mop"], seed + 1, .115 * mop)


def boulder(m, x, y, size, material="stone"):
    """In the meadow, or below the terrace."""
    round_, rings, points = 40, 22, []
    z0 = ground(x, y) if y > rim(x) else -2.6
    for i in range(rings):
        t = math.pi * i / (rings - 1)
        for k in range(round_):
            a = 2 * math.pi * k / round_
            wide = size * (1 + .30 * noise.noise(Vector((math.cos(a) * 1.2 + x, math.sin(a) * 1.2, math.cos(t) * 1.2 + y))))
            points.append((x + wide * math.sin(t) * math.cos(a), y + wide * math.sin(t) * math.sin(a), z0 + size * .28 + .72 * wide * math.cos(t)))
    mesh("boulder", points, grid(round_, rings, True)[:, ::-1], m[material])


def tower(m, at, r, h, dome_, lean, flag=False, windows=((-1.9, .62), (-1.3, .40), (-1.65, .22))):
    turned, at = (0, lean, 0), Vector(at)
    turn = Euler(turned).to_matrix()
    lathe("tower", [(r * 1.30, -1), (r * 1.28, 0), (r * 1.12, h * .12), (r * .92, h * .45), (r * .95, h * .80), (r * 1.18, h * .90), (r * 1.24, h * .97), (r * 1.22, h)], m["plaster"], 64, at=at, turned=turned)
    for up in (.10, .87):
        lathe("band", [(r * 1.06, h * up - .04), (r * 1.33, h * up - .03), (r * 1.38, h * up + .10 * r), (r * 1.33, h * up + .20 * r), (r * 1.06, h * up + .21 * r)], m["violet"], 64, at=at, turned=turned)
    lathe("dome", [(r * 1.42, h), (r * 1.55, h + .10), (r * 1.46, h + dome_ * .22), (r * 1.22, h + dome_ * .46), (r * .80, h + dome_ * .74), (r * .38, h + dome_ * .98), (r * .13, h + dome_ * 1.24), (.02, h + dome_ * 1.60)],
          m["gold roof"], 64, at=at, turned=turned)
    lathe("rim", [(r * 1.44, h - .02), (r * 1.60, h + .02), (r * 1.62, h + .12), (r * 1.52, h + .18)], m["gold"], 64, at=at, turned=turned)
    top = at + turn @ Vector((0, 0, h + dome_ * 1.55))
    ball(top + Vector((0, 0, .12)), (.12 * r + .05,) * 3, m["gold"])
    if flag:
        tube([top + Vector((0, 0, .1)), top + Vector((0, 0, 1.2))], .035, m["bark"])
        points = [(u * 1.25, .10 * math.sin(u * 5), (v - .5) * .62 * (1 - .55 * u)) for v in (0, .5, 1) for u in np.linspace(0, 1, 16)]
        mesh("flag", points, grid(16, 3), m["flag"]).location = top + Vector((.03, 0, .92))
    for a, up in windows:
        reach = r * (.95 if .3 < up < .85 else 1.05)
        place = at + turn @ Vector((math.cos(a) * reach, math.sin(a) * reach, h * up))
        for profile, name in (([(0, .06), (.30, .06), (.36, 0)], "violet"), ([(0, .085), (.235, .085)], "window")):
            pane = lathe("window", profile, m[name], 28, at=place, turned=(math.pi / 2, 0, a + math.pi / 2), smooth=name != "window")
            pane.scale = (min(.72 * r, .92), min(1.25 * r, 1.6), 1)


def wall(m, points_, high, thick=.5):
    """A curved wall of the village: violet foot, cream band, violet top with a golden line."""
    line = spline([Vector(p) for p in points_], 90)
    layers = [(-.8, 1.10, "violet"), (high * .18, 1.10, "violet"), (high * .20, 1.0, "plaster wall"), (high * .72, 1.0, "plaster wall"), (high * .74, 1.22, "violet"), (high * .90, 1.28, "violet"), (high * .92, 1.16, "gold"), (high * .96, 1.16, "gold"), (high * .965, 1.05, "violet"), (high, .8, "violet"), (high, 0, "violet")]
    for a, b in zip(layers[:-1], layers[1:]):
        if a[2] != b[2] and a[0] != b[0] and abs(a[0] - b[0]) > high * .03:
            continue
        points = []
        for z, wide in ((a[0], a[1]), (b[0], b[1])):
            for i, p in enumerate(line):
                ahead = (line[min(i + 1, 89)] - line[max(i - 1, 0)]).normalized()
                points.append(tuple(Vector((p.x, p.y, p.z)) + Vector((ahead.y, -ahead.x, 0)) * wide * thick + Vector((0, 0, z))))
        mesh("wall", points, grid(90, 2), m[b[2]])


def village(m):
    """In the gap between the menu and the gate."""
    tower(m, (-6.6, 19.5, -.2), 2.9, 7.6, 3.6, .02, True, ((-1.25, .66), (-1.72, .66), (-.90, .40), (-1.85, .38), (-1.40, .24)))
    tower(m, (-1.7, 22, -.6), 1.45, 8.4, 2.7, -.035, True)
    tower(m, (-11.6, 17.0, .2), 1.8, 6.4, 2.7, .05, True)
    tower(m, (2.6, 25, -1.2), 1.15, 6.4, 2.0, .05)
    tower(m, (-3.6, 16.0, -.1), 1.05, 3.6, 1.8, .03)
    tower(m, (13.8, 25, -1), 1.7, 6.6, 2.6, -.03, True)
    wall(m, [(-19, 10.8, .9), (-13.5, 12.4, .5), (-8, 13.4, .1), (-3, 13.6, -.1), (1.5, 14.2, -.2), (5.5, 15.4, -.3)], 2.3)


def path_points():
    """The way from the edge of the terrace to the gate."""
    return [(p.x, p.y) for p in spline([Vector((1.0, -2.0, 0)), Vector((1.5, -1.0, 0)), Vector((3.0, .6, 0)), Vector((3.9, 2.3, 0))], 17)]


def path(m):
    own = random.Random(6)
    for i, (x, y) in enumerate(path_points()):
        for side in (-1, 1):
            if own.random() < .12:
                continue
            sides, reach = 11, own.uniform(.27, .36) * (1 if i < 14 else .9)
            cx, cy = x + side * .34 + own.uniform(-.06, .06), y + own.uniform(-.08, .08) + side * .05
            wide = [own.uniform(.86, 1.10) for _ in range(sides)]
            points = [(q * reach * wide[k] * math.cos(2 * math.pi * k / sides), .80 * q * reach * wide[k] * math.sin(2 * math.pi * k / sides), z)
                      for q, z in ((1.0, -.2), (1.02, .02), (.97, .055), (.88, .068), (.5, .075), (.01, .072)) for k in range(sides)]
            slab = mesh("slab", points, grid(sides, 6, True), m["slab"])
            slab.location, slab.rotation_euler = (cx, cy, ground(cx, cy)), (own.uniform(-.05, .05), own.uniform(-.05, .05), own.uniform(0, 6))


def plants(m):
    """Grass, flowers, mushrooms, shoots and boulders."""
    own = random.Random(31)
    paths = path_points()

    def free(x, y, near=.62):
        if y < rim(x) + .25:
            return False
        if min(math.hypot(x - a, y - b) for a, b in paths) < near:
            return False
        return all(math.hypot((x - at.x), (y - at.y) * 1.25) > r for at, r in ((GATE, 4.9), (NEST, 1.05)))

    short, long = [], []
    count = 15000 if not WITHERED else 3200
    while len(short) < count:
        y = own.uniform(0, 1) ** 1.5 * 16 - 3.1
        x = own.uniform(-1, 1) * (8 + (y + 12.4) * .62)
        if free(x, y) and noise.noise(Vector((x * .45, y * .45, 3))) > -.25:
            short.append(((x, y, ground(x, y) - .02), own.uniform(.10, .26) * (1 if not WITHERED else .8), own.uniform(0, 6.3), own.uniform(.1, .6)))
    spots = [(-6.4, -1.9, 34), (-4.6, -2.2, 26), (-8.4, .2, 30), (-1.6, -1.9, 24), (1.7, -2.2, 18), (3.0, -1.9, 14), (-3.0, .9, 18), (-1.6, 3.4, 18), (5.0, 4.9, 16), (6.6, 1.5, 20), (-5.4, 4.4, 20), (9.6, 4.4, 20), (6.5, -.7, 16), (-2.9, -.5, 10)]
    for x, y, n in spots:
        for _ in range(n if not WITHERED else n // 3):
            a, r = own.uniform(0, 6.3), abs(own.gauss(0, .42))
            px, py = x + r * math.cos(a), y + r * math.sin(a)
            if py > rim(px) + .1:
                long.append(((px, py, ground(px, py) - .04), own.uniform(.42, .98), own.uniform(0, 6.3), own.uniform(.45, 1.15)))
    tufts(short, m["grass"], 1)
    tufts(long, m["curls"], 2)
    if not WITHERED:
        petals = {"petal pink": [], "petal yellow": [], "petal white": []}
        flower = [(0, 0, 0)] + [(.085 * (1 if k % 2 else .42) * math.cos(k * math.pi / 5), .085 * (1 if k % 2 else .42) * math.sin(k * math.pi / 5), .02 if k % 2 else .004) for k in range(10)]
        while sum(map(len, petals.values())) < 520:
            cx, cy, s = own.choice(((-7.0, -.6, 1.5), (-3.2, -1.2, 1.1), (-1.0, -1.7, .8), (2.7, -1.3, .7), (6.2, 2.8, .9), (-1.0, 1.8, 1.0), (-4.4, 2.8, 1.3), (7.0, .3, .8)))
            x, y = own.gauss(cx, s), own.gauss(cy, s * .7)
            if free(x, y):
                petals[own.choice(("petal pink", "petal pink", "petal white", "petal yellow"))].append(((x, y, ground(x, y) + own.uniform(.08, .20)), (own.uniform(-.35, .5), own.uniform(-.4, .4), own.uniform(0, 6))))
        for name, places in petals.items():
            many("flowers", (flower, [(0, k + 1, (k + 1) % 10 + 1, (k + 1) % 10 + 1) for k in range(10)]), places, m[name])
        for x, y, n, big in ((-8.6, 2.2, 4, 1.7), (-5.6, 2.2, 3, .85), (5.4, 3.2, 3, .70), (-1.9, 5.6, 3, .80), (10.2, 5.2, 4, 1.15), (6.1, -.9, 3, .50), (2.5, -1.9, 3, .36), (-3.6, -.6, 3, .48)):
            for i in range(n):
                a, away = own.uniform(0, 6.28), 0 if i == 0 else own.uniform(.45, .8) * big
                at = (x + away * math.cos(a), y + away * math.sin(a) * .8)
                mushroom(m, (*at, ground(*at) - .04), big * (1 if i == 0 else own.uniform(.40, .70)), own.uniform(-.16, .16), own.uniform(0, 6), "cap" if (int(x * 3) + i) % 3 else "cap warm")
            lamp("POINT", (x, y - .35, .35 + .6 * big), (.30, .85, 1.0), 26 * big, .25, group="glow")
        for x, y, size, side in ((-9.9, 2.8, 2.1, 1), (-10.6, 2.3, 1.5, -1), (-1.35, 6.4, 1.4, -1), (4.6, 7.0, 1.2, 1), (11.0, 7.4, 1.7, -1), (-6.9, 4.8, 1.2, -1), (-2.6, -1.8, .72, 1), (7.0, 1.1, .8, 1)):
            curl(m, (x, y, ground(x, y) - .1), size, .15, side, m["shoot"])
    for x, y, size in ((-7.9, 2.7, .7), (-8.6, 3.5, 1.05), (4.9, 5.6, .5), (10.4, 6.6, .9), (11.3, 5.9, .6), (-1.6, 6.9, .7), (7.2, 2.3, .34), (-5.2, .1, .30), (3.0, -.9, .22), (6.2, -.2, .26), (-10.8, .4, .9), (8.5, 3.4, .42)):
        boulder(m, x, y, size)
    for x, y, size in ((6.9, -3.1, .9), (8.8, -1.6, 1.3), (5.4, -4.3, .6), (10.4, -.2, 1.5)):
        boulder(m, x, y, size)


def egg_reach(z):
    c = max(-1, min(1, 2 * z / EGG_H - 1))
    return EGG_R * math.sqrt(max(0, 1 - c * c)) * (1 - .17 * c)


def nest(m):
    """The hatchling: ours, small and round, still with half of its shell on its head. In the withered valley its
    egg is whole."""
    base = empty("nest", (NEST.x, NEST.y, ground(NEST.x, NEST.y)), -14)
    base.scale = (.92,) * 3
    own = random.Random(1)
    for _ in range(520):
        a, r, z = own.uniform(0, 2 * math.pi), .80 + own.gauss(0, .13), .04 + abs(own.gauss(0, .15))
        long, rise = own.uniform(.35, .75) / .78, own.uniform(-.10, .14)
        straw = [(r * (1 + .48 * (k / 4 - .5) ** 2) * math.cos(a + long * (k / 4 - .5)), r * (1 + .48 * (k / 4 - .5) ** 2) * math.sin(a + long * (k / 4 - .5)), z + rise * (k / 4 - .5) * 2) for k in range(5)]
        stalk = tube(straw, own.uniform(.009, .021), m["straw" if own.random() < .7 else "twig"], base)
        stalk.data.splines[0].bezier_points[0].radius = stalk.data.splines[0].bezier_points[-1].radius = .25
    shell = m["shell"]
    if WITHERED:
        profile = [(egg_reach(EGG_H / 2 * (1 - math.cos(math.pi * i / 59))) + .0005, EGG_H / 2 * (1 - math.cos(math.pi * i / 59))) for i in range(60)]
        lathe("egg", profile, shell, 120, base)
        return
    steps, teeth = 144, 13
    peaks = [own.uniform(.10, .26) for _ in range(teeth)]

    def jag(k):
        t = k / steps * teeth
        return (1 - abs(2 * (t % 1) - 1)) * peaks[int(t) % teeth] - .08

    def part(low):
        rows, points = 30, []
        for i in range(rows):
            for k in range(steps):
                a, edge = 2 * math.pi * k / steps, EGG_H * .47 + jag(k)
                z = edge * i / (rows - 1) if low else EGG_H - (EGG_H - edge) * i / (rows - 1)
                points.append((max(.0005, egg_reach(z)) * math.cos(a), max(.0005, egg_reach(z)) * math.sin(a), z))
        thing = mesh("shell", points, grid(steps, rows, True), shell, parent=base)
        solid = thing.modifiers.new("solid", "SOLIDIFY")
        solid.thickness, solid.offset = .045, -1
        return thing

    part(True)
    cap = part(False)
    cap.location, cap.rotation_euler = (.06, .20, .56), (-.34, .16, .3)
    skin, pale = m["skin baby"], m["skin pale"]
    ball((0, -.02, 1.20), (.56, .50, .50), skin, parent=base)
    ball((0, -.40, 1.03), (.27, .27, .165), pale, parent=base)
    ball((0, -.38, 1.115), (.245, .255, .130), skin, parent=base)
    for side in (-1, 1):
        ball((side * .085, -.612, 1.165), (.017, .013, .013), m["black"], (0, side * .5, 0), base, 16)
        eye = Vector((side * .235, -.375, 1.36))
        white = ball(eye, EYE_REACH, m["eye white"], (.12, 0, side * .20), base)
        white["number"] = EYES + (side > 0)
        eyes.append((base, eye))
        lid = ball(eye + Vector((0, .012, .030)), (.206, .142, .215), skin, (-.42, 0, side * .20), base)
        cut = lid.modifiers.new("cut", "BOOLEAN")
        block = box("block", (1, 1, 1), eye + Vector((0, -.05, -.435)), m["black"], base, 0)
        block.rotation_euler = (.10, side * -.16, 0)
        block.hide_render = True
        cut.object, cut.operation = block, "DIFFERENCE"
        points = [(side * .48, .02, 1.36), (side * .84, .12, 1.56), (side * .74, .10, 1.32), (side * .90, .14, 1.24), (side * .72, .10, 1.12), (side * .76, .12, .96), (side * .49, .02, 1.04)]
        ear = mesh("ear", [(side * .46, .0, 1.20), *points], [(0, i + 1, i + 2, i + 2) for i in range(6)], m["fin"], False, uv=[(.5, 0), *[(.5, .9 if i % 2 else .4) for i in range(7)]], parent=base)
        ear.modifiers.new("solid", "SOLIDIFY").thickness = .04
        ball((side * .40, -.64, .97), (.135, .105, .085), skin, (.3, side * .2, 0), base)
        for i in range(3):
            claw = lathe("claw", [(.034, 0), (.026, .06), (.0005, .115)], m["cream"], 14, base, (side * .40 + (i - 1) * .078, -.725, .93), turned=(2.35, 0, 0))
        little = tube([(side * .20, .02, 1.60), (side * .26, .04, 1.80), (side * .38, .06, 1.96)], .060, m["horn"], base)
        for i, p in enumerate(little.data.splines[0].bezier_points):
            p.radius = 1 - .42 * i
    smile = [(math.sin(a) * .262, -.40 - math.cos(a) * .262, .995 + .075 * abs(math.sin(a)) ** 1.5) for a in np.linspace(-1.05, 1.05, 11)]
    tube(smile, .011, m["black"], base)
    for a in (.3, 2.6, 4.2, 5.6):
        bit = mesh("bit", [(0, 0, 0), (.22, .04, .02), (.10, .19, .03)], [(0, 1, 2, 2)], shell, False, parent=base)
        bit.location, bit.rotation_euler = (1.02 * math.cos(a), 1.02 * math.sin(a), .06), (own.uniform(-.5, .5), own.uniform(-.5, .5), a)
        bit.modifiers.new("solid", "SOLIDIFY").thickness = .035


def shell_material():
    """A shell with golden spots that have a dark rim, and fine lines like in glaze."""
    m = Material("shell")
    at = m.n("TexCoord").outputs["Object"]
    spots = m.n("TexVoronoi", i_Vector=at, i_Scale=2.5, i_Randomness=.8).outputs["Distance"]
    base = (.13, .045, .52) if not WITHERED else (.045, .025, .10)
    colour = m.ramp(m.math("ADD", m.math("MULTIPLY", m.noise(2.2, 4, .6, at, .8), .8), .1), [(.36, tuple(c * .45 for c in base)), (.52, base), (.70, (.38, .20, .88) if not WITHERED else (.10, .06, .17))])
    colour = dabs(m, colour, 5, .45, at)
    colour = m.mix(m.spread(spots, .24, .30, .75, 0), colour, tuple(c * .3 for c in base))
    colour = m.mix(m.spread(spots, .20, .24, 1, 0), colour, (1.0, .74, .20) if not WITHERED else (.17, .12, .14))
    glaze = m.n("TexVoronoi", feature="DISTANCE_TO_EDGE", i_Vector=at, i_Scale=9).outputs["Distance"]
    colour = m.mix(m.spread(glaze, 0, .025, .30, 0), colour, tuple(c * .4 for c in base))
    return m.finish(colour, .28, 0, m.bump(m.math("ADD", m.spread(spots, .20, .27, 1, 0), m.math("MULTIPLY", m.noise(24, 3, .5, at), .2)), .45, .04), .6, Coat_Weight=.5, Coat_Roughness=.15)


def lawn_material():
    """Meadow: patches of clover and of dry grass, worn earth beside the path."""
    m = Material("lawn")
    broad, small = m.noise(.5, 4, .55, twist=.6), m.noise(3.2, 4, .6, twist=.8)
    colour = m.ramp(m.math("ADD", m.math("MULTIPLY", broad, .6), m.math("MULTIPLY", small, .4)), [(.34, (.024, .090, .020)), (.50, (.070, .21, .022)), (.66, (.19, .38, .035))])
    colour = dabs(m, colour, 9, .75)
    colour = m.mix(m.spread(m.noise(.38, 3, .5), .56, .68, 0, .55), colour, (.32, .40, .05))
    blades = m.noise(60, 3, .6)
    colour = m.mix(m.spread(blades, .52, .66, 0, .5), colour, (.30, .48, .06))
    x, y, _ = m.n("SeparateXYZ", v0=m.place()).outputs
    t = m.math("DIVIDE", m.math("ADD", y, 3), 5.3)
    middle = m.math("MULTIPLY", m.math("MULTIPLY", m.math("SINE", m.math("MULTIPLY", t, 3)), .8), m.math("SUBTRACT", 1, t))
    away = m.math("ADD", m.math("ABSOLUTE", m.math("SUBTRACT", x, middle)), m.math("MULTIPLY", m.math("SUBTRACT", small, .5), 1.6))
    worn = m.math("MULTIPLY", m.spread(away, .95, 1.45, .9, 0), m.spread(y, 2.3, 2.8, 1, 0))
    colour = m.mix(worn, colour, dabs(m, m.mix(m.spread(small, .35, .65), (.12, .060, .055), (.30, .17, .10)), 10, .7))
    return m.finish(shaded(m, colour, (.03, .09, .02), (.2, .4, .04), .1), .9, 0, m.bump(m.math("ADD", small, m.math("MULTIPLY", blades, .5)), .55, .08), .15)


def dead_lawn():
    m = Material("dead lawn")
    broad, small = m.noise(.5, 4, .55, twist=.6), m.noise(3.2, 4, .6, twist=.8)
    colour = dabs(m, m.ramp(m.math("ADD", m.math("MULTIPLY", broad, .6), m.math("MULTIPLY", small, .4)), [(.34, (.020, .012, .030)), (.50, (.060, .040, .066)), (.66, (.13, .090, .12))]), 8, .7)
    cracks = m.n("TexVoronoi", feature="DISTANCE_TO_EDGE", i_Vector=m.n("VectorMath", operation="ADD", v0=m.place(), v1=m.n("VectorMath", operation="SCALE", v0=m.n("TexNoise", i_Vector=m.place(), i_Scale=1.1).outputs[1], i_Scale=.7).outputs[0]).outputs[0], i_Scale=.62, i_Randomness=1.0).outputs["Distance"]
    line = m.spread(cracks, .004, .030, 1, 0)
    # Close to the gate the cracks glow.
    near = m.spread(m.n("VectorMath", operation="DISTANCE", v0=m.place(), v1=(GATE.x, GATE.y, .3)).outputs[1], 1.5, 9.5, 1, 0)
    colour = m.mix(line, colour, (.012, .006, .02))
    glow = m.math("MULTIPLY", m.math("MULTIPLY", line, m.math("MULTIPLY", near, near)), m.math("MULTIPLY", m.switch("crystal"), 3.2))
    height = m.math("SUBTRACT", small, m.math("MULTIPLY", line, .9))
    return m.finish(shaded(m, colour, (.02, .012, .03), (.15, .10, .14), .1), .85, 0, m.bump(height, .7, .10), .2, Emission_Color=(1.0, .09, .80, 1), Emission_Strength=glow)


def plaster_material():
    """Cream walls whose bricks look out where the plaster is gone."""
    m = Material("plaster")
    at = m.n("TexCoord").outputs["Object"]
    x, y, z = m.n("SeparateXYZ", v0=at).outputs
    around = m.n("CombineXYZ", v0=m.math("MULTIPLY", m.math("ARCTAN2", y, x), 1.25), v1=z, v2=0).outputs[0]
    colour = dabs(m, m.ramp(m.noise(.8, 4, .55, at, .8), [(.34, (.42, .26, .30)), (.50, (.72, .53, .36)), (.68, (.92, .75, .50))]), 3.2, .5, at)
    bricks = m.n("TexBrick", i_Vector=around, i_Color1=(.52, .24, .20, 1), i_Color2=(.70, .36, .24, 1), i_Mortar=(.22, .12, .18, 1), i_Scale=2.6, i_Mortar_Size=.022)
    gone = m.spread(m.noise(.9, 4, .6, at), .57, .60)
    rim = m.math("MULTIPLY", m.spread(m.noise(.9, 4, .6, at), .55, .57), m.math("SUBTRACT", 1, gone))
    colour = m.mix(m.math("MULTIPLY", rim, .5), m.mix(gone, colour, bricks.outputs[0]), (.30, .16, .22))
    height = m.math("SUBTRACT", m.noise(4, 3, .5, at), m.math("MULTIPLY", gone, .6))
    return m.finish(shaded(m, colour, (.40, .25, .30), (.9, .74, .5), .35), .8, 0, m.bump(height, .5, .06), .2)


def roof_material():
    """Golden tiles in rows that run around the dome in a spiral."""
    m = Material("gold roof")
    at = m.n("TexCoord").outputs["Object"]
    x, y, z = m.n("SeparateXYZ", v0=at).outputs
    turn = m.math("DIVIDE", m.math("ARCTAN2", y, x), 2 * math.pi)
    rows = m.math("ADD", m.math("MULTIPLY", z, 4.2), turn)
    row, down = m.math("FLOOR", rows), m.math("FRACT", rows)
    across = m.math("FRACT", m.math("ADD", m.math("MULTIPLY", turn, 22), m.math("MULTIPLY", row, .5)))
    off = m.math("ABSOLUTE", m.math("SUBTRACT", across, .5))
    # Each tile is round below: where it ends the one under it is in its shadow.
    end = m.math("ADD", down, m.math("MULTIPLY", m.math("MULTIPLY", off, off), -1.5))
    tile = m.noise(1.0, 1, .5, m.n("CombineXYZ", v0=m.math("FLOOR", m.math("ADD", m.math("MULTIPLY", turn, 22), m.math("MULTIPLY", row, .5))), v1=row, v2=0).outputs[0])
    colour = m.ramp(m.math("ADD", m.math("MULTIPLY", end, .5), m.math("MULTIPLY", tile, .55)), [(.12, (.48, .17, .05)), (.42, (.88, .46, .09)), (.78, (1.0, .80, .28))])
    colour = m.mix(m.spread(end, -.12, .04, .85, 0), colour, (.28, .07, .10))
    colour = m.mix(m.spread(off, .43, .48, 0, .5), colour, (.30, .09, .08))
    return m.finish(shaded(m, colour, (.45, .17, .05), (1, .8, .3), .3), .40, .15, m.bump(m.math("SUBTRACT", end, m.spread(off, .42, .5, 0, .4)), .6, .05), .45)


def materials():
    m = {"black": plain("black", (.01, .01, .01), .6), "cream": plain("cream", (.80, .70, .50), .5), "straw": plain("straw", (.86, .58, .16), .8), "twig": plain("twig", (.40, .20, .07), .85),
         "eye white": plain("eye white", (.80, .80, .80), .22, 0, 0, 3, 0), "sign wood": timber("sign wood", (.15, .055, .050), (.38, .165, .075), (.70, .37, .16), .9),
         "stalk": painted("stalk", (.55, .36, .22), (.88, .72, .36), (1.0, .92, .62), 2.0, streak=.6),
         "shoot": painted("shoot", (.06, .20, .04), (.16, .42, .05), (.50, .72, .10), 1.4, edge=.4), "vine leaf": leaf_green("vine leaf", (.05, .22, .03), (.40, .62, .06)),
         "dark shoot": painted("dark shoot", (.012, .006, .022), (.045, .018, .070), (.14, .06, .19), 2.0, .5, .5, .8, .6),
         "skin baby": painted("skin baby", (.02, .16, .17), (.05, .42, .38), (.22, .70, .52), 3.2, .46, .1, .2, .12, detail=.35),
         "skin pale": painted("skin pale", (.52, .36, .16), (.92, .74, .40), (1.0, .92, .66), 3.0, .5, .1, .2, .1, detail=.25),
         "horn": painted("horn", (.62, .24, .05), (.98, .60, .14), (1.0, .86, .42), 3.0, .4), "gem dead": plain("gem dead", (.05, .03, .07), .25, 0, .4, 5, .1),
         "shell": shell_material(),
         **{f"petal {name}": plain(f"petal {name}", colour, .6, 0, 0) for name, colour in (("pink", (.95, .20, .55)), ("yellow", (1.0, .78, .10)), ("white", (.95, .92, 1.0)))}}
    awake = {"cliff": (rocky, (.060, .038, .095), (.165, .110, .205), (.33, .23, .33), .62, .7, .45, 1.6), "stone": (rocky, (.100, .074, .140), (.25, .19, .245), (.47, .37, .37), 1.25, .9),
             "slab": (rocky, (.150, .100, .150), (.36, .27, .29), (.62, .50, .44), 1.5, .5), "earth": (rocky, (.095, .042, .036), (.25, .125, .075), (.44, .25, .14), 1.1, .5, .4),
             "hill 0": (painted, (.05, .16, .06), (.10, .28, .06), (.24, .44, .08), .30, .9, .1, 0, .2), "hill 1": (painted, (.10, .17, .20), (.16, .29, .20), (.27, .42, .22), .22, .9, .1, 0, .2),
             "hill 2": (painted, (.24, .20, .42), (.32, .29, .48), (.44, .40, .52), .15, .9, .1, 0, .1),
             "mop": (shaggy, (.020, .085, .012), (.085, .26, .018), (.42, .62, .05), True, .5), "grass": (shaggy, (.030, .11, .015), (.12, .32, .025), (.46, .66, .06), False, .6),
             "curls": (shaggy, (.06, .18, .02), (.32, .52, .03), (.90, .92, .16), False), "bark": (bark_material, (.075, .036, .058), (.23, .110, .085), (.52, .30, .17)),
             "bark green": (bark_material, (.013, .062, .056), (.03, .17, .125), (.13, .40, .23)), "violet": (painted, (.14, .04, .26), (.30, .10, .46), (.52, .24, .66), 1.2),
             "plaster wall": (painted, (.36, .19, .34), (.58, .36, .50), (.80, .58, .62), .7, .72, .3, .3), "gold": (painted, (.55, .20, .05), (.95, .55, .10), (1.0, .84, .34), 1.6, .30, .2, .7, .3),
             "flag": (plain, (.03, .08, .55), .8, 0, .3)}
    withered = {"cliff": (rocky, (.030, .020, .045), (.080, .055, .095), (.17, .12, .18), .62, 0, .45), "stone": (rocky, (.040, .028, .058), (.105, .075, .120), (.22, .17, .23), 1.25),
                "slab": (rocky, (.050, .034, .064), (.130, .095, .140), (.27, .21, .27), 1.5), "earth": (rocky, (.030, .020, .040), (.075, .050, .085), (.15, .11, .16), 1.1, 0, .4),
                **{f"hill {i}": (painted, (.030, .022, .050), (.070, .050, .095), (.14, .10, .17), .3) for i in range(3)},
                "mop": (shaggy, (.014, .010, .020), (.060, .042, .066), (.16, .115, .15)), "grass": (shaggy, (.015, .010, .022), (.060, .040, .062), (.17, .12, .14), False),
                "curls": (shaggy, (.018, .010, .028), (.070, .035, .085), (.20, .11, .20), False), "bark": (bark_material, (.018, .012, .026), (.055, .038, .062), (.14, .10, .14)),
                "bark green": (bark_material, (.018, .012, .026), (.055, .038, .062), (.14, .10, .14)), "violet": (painted, (.030, .014, .050), (.075, .035, .105), (.16, .085, .20), 1.2),
                "plaster wall": (rocky, (.05, .032, .065), (.13, .090, .145), (.26, .19, .26), .7, 0, .3), "gold": (painted, (.06, .035, .05), (.17, .11, .13), (.33, .24, .24), 1.6, .5),
                "plaster": (rocky, (.05, .032, .065), (.13, .090, .145), (.26, .19, .26), .7, 0, .3), "gold roof": (painted, (.035, .020, .045), (.105, .065, .095), (.23, .155, .19), .9),
                "window": (plain, (.02, .012, .03), .3), "flag": (plain, (.045, .025, .065), .8, 0, .3)}
    for name, (make, *numbers) in (withered if WITHERED else awake).items():
        m[name] = make(name, *numbers)
    if WITHERED:
        m["lawn"] = dead_lawn()
    else:
        m.update({"lawn": lawn_material(), "plaster": plaster_material(), "gold roof": roof_material(), "window": glowing("window", "glow", (1.0, .66, .22), 1.5)})
    crowns = {"pink": ((.23, .015, .22), (.66, .085, .52), (1.0, .40, .78)), "blue": ((.010, .045, .19), (.030, .19, .52), (.14, .50, .86)), "violet": ((.09, .025, .26), (.27, .11, .60), (.58, .38, .92))}
    if WITHERED:
        crowns = {"pink": ((.012, .007, .020), (.052, .028, .068), (.13, .078, .15)), "blue": ((.008, .009, .022), (.032, .032, .068), (.090, .090, .16)), "violet": ((.011, .007, .022), (.043, .027, .074), (.115, .072, .165))}
    for name, tones in crowns.items():
        m[f"leaves {name}"], m[f"velvet {name}"] = shaggy(f"leaves {name}", *tones), velvet(f"velvet {name}", *tones)
        m[f"star {name}"] = plain(f"star {name}", tuple(min(1, c * .5 + .55) for c in tones[2]), .5, 0, 0)

    for name, dark, bright, spot in (("cap", (.012, .075, .36), (.05, .40, .82), (.60, 1.0, 1.0)), ("cap warm", (.40, .035, .14), (.95, .26, .12), (1.0, .88, .50))):
        cap = Material(name)
        at = cap.n("TexCoord").outputs["Object"]
        x, y, z = cap.n("SeparateXYZ", v0=at).outputs
        turn = cap.math("DIVIDE", cap.math("ARCTAN2", y, x), 2 * math.pi)
        reach = cap.math("SQRT", cap.math("ADD", cap.math("MULTIPLY", x, x), cap.math("MULTIPLY", y, y)))
        flames = cap.math("ABSOLUTE", cap.math("SINE", cap.math("MULTIPLY", turn, 2 * math.pi * 11)))
        tone = cap.ramp(cap.math("ADD", cap.noise(3.5, 4, .6, at, .6), cap.math("MULTIPLY", cap.math("MULTIPLY", flames, reach), .35)), [(.36, dark), (.62, bright), (.90, tuple(min(1, part * 1.3 + .1) for part in bright))])
        tone = dabs(cap, tone, 9, .5, at)
        dots = cap.n("TexVoronoi", i_Vector=at, i_Scale=5).outputs["Distance"]
        tone = cap.mix(cap.spread(dots, .26, .33, .8, 0), tone, tuple(part * .5 for part in dark))
        tone = cap.mix(cap.spread(dots, .22, .27, 1, 0), tone, spot)
        under = cap.spread(cap.n("SeparateXYZ", v0=cap.n("NewGeometry").outputs["Normal"]).outputs[2], -.25, -.05, 1, 0)
        gills = cap.mix(cap.spread(cap.math("SINE", cap.math("MULTIPLY", turn, 2 * math.pi * 46)), -.2, .6), (.42, .22, .30), (.98, .80, .58))
        tone = cap.mix(under, tone, gills)
        shine = cap.math("ADD", cap.spread(dots, .20, .28, .8, 0), cap.math("MULTIPLY", under, .35))
        m[name] = cap.finish(tone, .36, 0, cap.bump(cap.math("SUBTRACT", cap.math("MULTIPLY", flames, .3), cap.spread(dots, .22, .27, -.6, 0)), .5, .03), .5,
                             Emission_Color=tone, Emission_Strength=cap.math("MULTIPLY", cap.switch("glow"), shine))


    fin = Material("fin")
    out = fin.n("SeparateXYZ", v0=fin.n("TexCoord").outputs["UV"]).outputs[1]
    colour = fin.ramp(out, [(0, (.34, .05, .42)), (.45, (.85, .16, .30)), (1, (1.0, .55, .12))])
    colour = fin.mix(fin.spread(fin.noise(7, 4, .6), .45, .7, 0, .5), colour, (.45, .05, .25))
    m["fin"] = fin.finish(colour, .4, 0, fin.bump(fin.noise(16, 4, .6), .3, .02), .5)
    both = fin.n("MixShader", v0=.45, v1=fin.surface.outputs[0], v2=fin.n("BsdfTranslucent", i_Color=colour).outputs[0])
    fin.tree.links.new(both.outputs[0], next(node for node in fin.tree.nodes if node.type == "OUTPUT_MATERIAL").inputs[0])

    horn_ = Material("gate horn")
    tone = horn_.n("Attribute", attribute_name="vein").outputs["Fac"]
    colour = horn_.ramp(horn_.math("ADD", tone, horn_.math("MULTIPLY", horn_.math("SUBTRACT", horn_.noise(1.2, 3, .5), .5), .3)),
                        [(.0, (.50, .28, .20)), (.45, (.92, .66, .36)), (.80, (.98, .80, .48)), (1.0, (.62, .24, .10))] if not WITHERED else [(.0, (.09, .06, .11)), (.45, (.17, .12, .19)), (.80, (.24, .18, .26)), (1.0, (.10, .05, .12))])
    colour = dabs(horn_, colour, 4.5, .5)
    m["gate horn"] = horn_.finish(shaded(horn_, colour, (.34, .14, .12) if not WITHERED else (.05, .03, .08), (1.0, .88, .60) if not WITHERED else (.34, .26, .38), .6, .5), .46, 0, horn_.bump(horn_.noise(9, 4, .6), .25, .03), .4)
    m["sign"] = glowing("sign", "gate", (1, 1, 1), 2.6) if not WITHERED else m["stone"]
    g = Material("gem lit")
    face = g.n("LayerWeight", i_Blend=.4).outputs["Facing"]
    light = g.mix(face, (1, 1, 1), (.34, .34, .34))
    m["gem lit"] = g.finish(light, .05, 0, None, .9, Transmission_Weight=.4, IOR=1.5, Emission_Color=light, Emission_Strength=g.math("MULTIPLY", g.switch("gate"), 1.1), Coat_Weight=.9)
    d = Material("dark crystal")
    at = d.n("TexCoord").outputs["Object"]
    veins = d.n("TexVoronoi", feature="DISTANCE_TO_EDGE", i_Vector=d.n("VectorMath", operation="ADD", v0=at, v1=d.n("VectorMath", operation="SCALE", v0=d.n("TexNoise", i_Vector=at, i_Scale=1.4).outputs[1], i_Scale=.6).outputs[0]).outputs[0], i_Scale=.95, i_Randomness=1.0).outputs["Distance"]
    line = d.math("MULTIPLY", d.spread(veins, .004, .032, 1, 0), d.spread(d.noise(.9, 3, .5, at), .40, .58))
    halo = d.math("MULTIPLY", d.spread(veins, .0, .20, 1, 0), d.spread(d.noise(.9, 3, .5, at), .40, .62))
    colour = d.ramp(d.noise(1.3, 4, .6, at, 1.0), [(.34, (.012, .004, .030)), (.55, (.060, .010, .105)), (.72, (.20, .025, .27))])
    colour = d.mix(d.math("MULTIPLY", halo, .5), colour, (.55, .03, .50))
    glow = d.math("ADD", d.math("MULTIPLY", line, 3.4), d.math("MULTIPLY", halo, .28))
    m["dark crystal"] = d.finish(colour, .13, 0, d.bump(d.noise(5, 4, .6, at), .15, .04), .8, Emission_Color=(1.0, .10, .85, 1), Emission_Strength=d.math("MULTIPLY", d.switch("crystal"), glow), Coat_Weight=.7, Coat_Roughness=.08)
    return m


def light(m):
    """A low sun from the right, the sky behind; in the withered valley what is left of the moon."""
    lamp("SUN", (11, -9, 9), *((((.42, .36, .85), .55)) if WITHERED else ((1.0, .68, .38), 3.5)), .05, (0, 2.5, 0))
    lamp("SUN", (-12, 26, 10), *((((.75, .20, .75), .75)) if WITHERED else ((1.0, .42, .60), 2.2)), .20, (0, 2, 1))
    lamp("AREA", (-8, -12, 8), (.62, .55, 1.0), 90 if WITHERED else 380, 6, (0, 1, 1.5))
    if WITHERED:
        lamp("AREA", (GATE.x, GATE.y - 4, 5.5), (1.0, .25, .85), 200, 3, (GATE.x, GATE.y - 6, 0), "crystal")


SKY = ((.20, .13, .42), .20) if WITHERED else ((.34, .27, .62), .52)


def write_places(scene, camera):
    """Where in the picture everything is, for the launcher."""
    from bpy_extras.object_utils import world_to_camera_view

    bpy.context.view_layer.update()

    def seen(point):
        at = world_to_camera_view(scene, camera, Vector(point))
        return [round(at.x * STAGE[0], 1), round((1 - at.y) * STAGE[1], 1)]

    def around(points):
        xs, ys = zip(*map(seen, points))
        return [max(0, math.floor(min(xs))), max(0, math.floor(min(ys))), min(STAGE[0], math.ceil(max(xs))), min(STAGE[1], math.ceil(max(ys)))]

    foot = Vector((GATE.x, GATE.y, ground(GATE.x, GATE.y)))
    middle, side, top = (seen(foot + Vector(way) * GATE_SIZE) for way in ((0, 0, 2.5), (2.1, 0, 2.5), (0, 0, 5.5)))
    found = {"things": THINGS, "gate": [*middle, round(side[0] - middle[0], 1), round(middle[1] - top[1], 1)], "centre": list(GATE), "eyes": [],
             "box": around([foot + Vector((x, y, z)) * GATE_SIZE for x in (-3.9, 3.9) for y in (-3.4, 1) for z in (-.3, 6.9)])}
    for base, eye in eyes:
        middle = seen(base.matrix_world @ (eye + Vector((0, -EYE_REACH[1] * .9, 0))))
        side, top = seen(base.matrix_world @ (eye + Vector((EYE_REACH[0], 0, 0)))), seen(base.matrix_world @ (eye + Vector((0, 0, EYE_REACH[2]))))
        found["eyes"].append([*middle, round(math.dist(middle, side), 2), round(math.dist(middle, top), 2)])
    base, corners = written
    found["board"] = [seen(base.matrix_world @ Vector(corner)) for corner in corners]
    with open(os.path.join(WORK, "places.json"), "w", encoding="ascii") as file:
        json.dump(found, file)
    return found


TREES = (((-9.6, 7.4), 1.30, "pink"), ((-5.9, 10.2), .84, "violet"), ((-13.2, 9.6), 1.4, "blue"), ((9.6, 13.6), .86, "pink"), ((13.9, 12.8), 1.0, "violet"), ((-1.2, 15.6), .86, "pink"))
HILLS = ((-17, 34, 17, 8.0, 0), (6, 36, 15, 6.0, 0), (24, 36, 17, 9.0, 0), (-4, 50, 24, 10.5, 1), (30, 56, 26, 13, 1), (-34, 54, 24, 13, 1), (8, 74, 46, 15, 2))


def make_valley(m, locked=False):
    terrace(m)
    village(m)
    with Numbered("gate"):
        horn_gate(m, GATE, GATE_SIZE, -4, 5)
        signpost(m, (-.62, 3.0), -7, 1.55)
        if WITHERED or locked:
            dark_crystals(m, GATE, GATE_SIZE, 3)
    path(m)
    plants(m)
    with Numbered("nest"):
        nest(m)
    make_cliff(m, [(4.4, 17), (7.5, 16.2), (11, 14.6), (14.2, 11.5), (18, 8.5), (24, 6.5)], 5.2, 8, 1.2)
    for i, ((x, y), size, colour) in enumerate(TREES):
        if WITHERED and i % 2 == 0:
            dead_tree(m, (x, y, ground(x, y)), size * 1.5, i + 3)
            continue
        trunk = [(0, 0, 0, .40 * size), (.16, 0, 1.0 * size, .28 * size), (-.12, 0, 2.2 * size, .24 * size), (.05, 0, 3.2 * size, .22 * size)]
        velvet_tree(m, (x, y, ground(x, y) - .1), trunk, (0, 0, 2.7 * size), 1.95 * size, 1.55 * size, colour, m["bark"], i + 11, 1.0, .85)
    # The large one on the right, whose fringes hang into the picture.
    trunk = [(0, 0, 0, .98), (-.42, .1, 1.5, .74), (-.10, .2, 3.4, .60), (-.62, .1, 5.4, .54), (-.35, 0, 7.6, .44)]
    velvet_tree(m, (10.55, 2.3, -.1), trunk, (-.5, .3, 7.75), 4.25, 2.5, "blue", m["bark green"], 7, 1.25, .78)
    for i, (x, y, wide, high, tone) in enumerate(HILLS):
        around, rings, points = 120, 40, []
        for r in range(rings):
            for k in range(around):
                a, t = 2 * math.pi * k / around, r / (rings - 1)
                rough = 1 + .12 * noise.noise(Vector((a * 1.4, t * 3, i)))
                points.append((x + wide * t * math.cos(a), y + wide * .6 * t * math.sin(a), -4 + high * (math.cos(t * math.pi) + 1) / 2 * rough + 2.0 * (1 - t)))
        mesh("hill", points, grid(around, rings, True), m[f"hill {tone}"])


def main():
    scene = start(SIZE, int(os.environ.get("HT_ART_PERCENT", 100)))
    m = materials()
    make_valley(m, MODE == "locked")
    light(m)
    view = bpy.data.cameras.new("camera")
    view.lens, view.sensor_width = LENS, 36
    camera = scene.camera = link(bpy.data.objects.new("camera", view))
    camera.location, camera.rotation_euler = EYE, (LOOK - EYE).to_track_quat("-Z", "Y").to_euler()
    if MODE in ("awake", "withered"):
        for group in REST:
            light_only(scene, SKY, group)
            render(scene, WORK, f"{MODE}-{group}")
        return
    if MODE == "look":
        scale, part = float(REST[1]) if len(REST) > 1 else .5, [float(number) for number in REST[2:6]]
        light_only(scene, SKY, "sun", "gate", "glow", "crystal")
        scene.render.resolution_percentage, scene.cycles.samples = int(scale * 100), 48
        if part:
            crop(scene, STAGE, [part[0] * STAGE[0], part[1] * STAGE[1], part[2] * STAGE[0], part[3] * STAGE[1]])
        render(scene, WORK, f"look-{REST[0]}", ("marks", "Position"))
        if REST[0] == "withered":
            return
    places = write_places(scene, camera)
    if MODE == "locked":
        crop(scene, STAGE, places["box"])
        for group in ("sun", "crystal"):
            light_only(scene, SKY, group)
            render(scene, WORK, f"locked-{group}")
    elif MODE == "marks":
        light_only(scene, SKY, "sun")
        scene.cycles.samples = 64
        render(scene, WORK, "marks", ("Normal", "colour", "marks", "Depth", "Index", "Position"))


main()
