"""What the launcher's pictures are made of: shapes and painted materials. Runs inside Blender, for
tools/launcher_scene.py and tools/launcher_kit.py."""

import math
import os
import random

import bpy
import numpy as np
from mathutils import Euler, Quaternion, Vector, noise

rng = random.Random(4)
switched = {}       # the strength of what glows by itself, by the light it belongs to
lamps = []          # each with its group and its power
worn = {"edge": .10, "corner": 1.0}     # how wide the painted edges are, and the dark in corners as a share
FACING = (math.pi / 2, 0, 0)            # a thing turned round z, now facing the player


def start(size, percent=100, samples=160):
    """An empty scene for Cycles on the graphics card, if there is one."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    preferences = bpy.context.preferences.addons["cycles"].preferences
    for kind in ("OPTIX", "CUDA", "HIP", "METAL", "ONEAPI"):
        try:
            preferences.compute_device_type = kind
        except TypeError:
            continue
        preferences.refresh_devices()
        found = [device for device in preferences.devices if device.type == kind]
        if found:
            for device in preferences.devices:
                device.use = device in found
            scene.cycles.device = "GPU"
            break
    cycles = scene.cycles
    cycles.samples, cycles.use_adaptive_sampling, cycles.adaptive_threshold = samples, True, .02
    cycles.use_denoising, cycles.denoiser = True, "OPENIMAGEDENOISE"
    cycles.max_bounces, cycles.diffuse_bounces, cycles.glossy_bounces, cycles.transmission_bounces = 6, 3, 3, 5
    cycles.sample_clamp_indirect, cycles.caustics_reflective, cycles.caustics_refractive = 4, False, False
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.resolution_percentage, scene.render.film_transparent = percent, True
    scene.render.threads_mode, scene.render.threads = "FIXED", max(1, (os.cpu_count() or 4) * 3 // 4)
    scene.render.use_persistent_data = True
    scene.world = bpy.data.worlds.new("world")
    layer = bpy.context.view_layer
    layer.use_pass_normal = layer.use_pass_z = layer.use_pass_object_index = layer.use_pass_position = True
    for name in ("colour", "marks"):
        extra = layer.aovs.add()
        extra.name, extra.type = name, "COLOR"
    return scene


def light_only(scene, sky, *groups):
    """Leaves only the lamps of these groups on. The sky, a colour and a strength, belongs to the sun."""
    for thing, group, power in lamps:
        thing.data.energy = power if group in groups else 0
    for group, nodes in switched.items():
        for node in nodes:
            node.outputs[0].default_value = 1 if group in groups else 0
    colour, strength = sky
    back = scene.world.node_tree.nodes["Background"]
    back.inputs[0].default_value, back.inputs[1].default_value = (*colour, 1), strength if "sun" in groups else 0


def render(scene, folder, name, extra=()):
    """The picture as linear numbers in folder/name.npz, and the passes named in `extra` beside it."""
    import OpenImageIO as oiio

    path = os.path.join(folder, name + ".exr")
    settings = scene.render.image_settings
    settings.media_type = "MULTI_LAYER_IMAGE"
    settings.file_format, settings.color_depth = "OPEN_EXR_MULTILAYER", "32"
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    file, channels, part = oiio.ImageInput.open(path), {}, 0
    while file.seek_subimage(part, 0):
        spec = file.spec()
        pixels = file.read_image(part, 0, 0, spec.nchannels, "float").reshape(spec.height, spec.width, -1)
        for i, channel in enumerate(spec.channelnames):
            channels[f"{spec.getattribute('name') or ''}.{channel}"] = pixels[..., i]
        part += 1
    file.close()
    os.remove(path)

    def pick(key, letters):
        return np.stack([next(v for k, v in channels.items() if key in k and k.endswith("." + letter)) for letter in letters], -1)

    letters = {"Combined": "RGBA", "Normal": "XYZ", "Position": "XYZ", "colour": "RGB", "marks": "RGB"}
    found = {key: pick(key, letters[key]).astype("float16") for key in ("Combined", *extra) if key in letters}
    for key in extra:
        if key not in letters:
            found[key] = next(v for k, v in channels.items() if key in k)
    np.savez(os.path.join(folder, name + ".npz"), **found)
    print("RENDERED", name, flush=True)


def crop(scene, stage, box_):
    """Only this part of the stage, in its pixels: left, top, right, bottom."""
    settings = scene.render
    settings.use_border = settings.use_crop_to_border = True
    settings.border_min_x, settings.border_max_x = box_[0] / stage[0], box_[2] / stage[0]
    settings.border_min_y, settings.border_max_y = 1 - box_[3] / stage[1], 1 - box_[1] / stage[1]


class Material:
    """Shorthand for the nodes of a material. `n` adds one: keywords i_Name set inputs, v0 the first."""

    def __init__(self, name):
        self.material = bpy.data.materials.new(name)
        self.material.use_nodes = True
        self.tree = self.material.node_tree
        self.tree.nodes.clear()
        self.surface = None

    def put(self, socket, value):
        if isinstance(value, bpy.types.NodeSocket):
            self.tree.links.new(value, socket)
        elif hasattr(value, "__len__") and len(value) == 3 and socket.type == "RGBA":
            socket.default_value = (*value, 1)
        else:
            socket.default_value = value

    def n(self, kind, **options):
        node = self.tree.nodes.new("ShaderNode" + kind)
        for key, value in options.items():
            if key.startswith("i_"):
                self.put(node.inputs[key[2:].replace("_", " ")], value)
            elif key[0] == "v" and key[1:].isdigit():
                self.put(node.inputs[int(key[1:])], value)
            else:
                setattr(node, key, value)
        return node

    def place(self):
        return self.n("NewGeometry").outputs["Position"]

    def noise(self, scale, detail=5, rough=.55, at=None, twist=0):
        node = self.n("TexNoise", i_Scale=scale, i_Detail=detail, i_Roughness=rough, i_Distortion=twist)
        self.put(node.inputs["Vector"], at or self.place())
        return node.outputs[0]

    def math(self, operation, a, b=0.0):
        return self.n("Math", operation=operation, v0=a, v1=b).outputs[0]

    def spread(self, value, low, high, to_low=0.0, to_high=1.0):
        return self.n("MapRange", v0=value, v1=low, v2=high, v3=to_low, v4=to_high).outputs[0]

    def mix(self, share, a, b):
        return self.n("MixRGB", v0=share, v1=a, v2=b).outputs[0]

    def ramp(self, value, stops):
        node = self.n("ValToRGB", v0=value)
        elements = node.color_ramp.elements
        while len(elements) < len(stops):
            elements.new(.5)
        for element, (at, colour) in zip(elements, stops):
            element.position, element.color = at, (*colour, 1)
        return node.outputs[0]

    def bump(self, height, strength, distance):
        return self.n("Bump", i_Strength=strength, i_Distance=distance, i_Height=height).outputs[0]

    def finish(self, colour, rough, metal=0.0, normal=None, specular=.35, **more):
        node = self.surface = self.n("BsdfPrincipled", i_Base_Color=colour, i_Roughness=rough, i_Metallic=metal,
                                     i_Specular_IOR_Level=specular)
        if normal is not None:
            self.put(node.inputs["Normal"], normal)
        for key, value in more.items():
            self.put(node.inputs[key.replace("_", " ")], value)
        self.n("OutputAOV", aov_name="colour", v0=colour)
        self.tree.links.new(node.outputs[0], self.n("OutputMaterial").inputs[0])
        return self.material

    def switch(self, name):
        node = self.n("Value")
        node.outputs[0].default_value = 0
        switched.setdefault(name, []).append(node)
        return node.outputs[0]


def plain(name, colour, rough=.6, metal=0.0, spots=.4, scale=6, bump=.3, distance=.01):
    m = Material(name)
    noise = m.noise(scale, 6, .62)
    dark = m.mix(m.spread(noise, .35, .68, 0, spots), colour, tuple(part * .35 for part in colour))
    return m.finish(dark, rough, metal, m.bump(noise, bump, distance))


def glowing(name, group, colour, strength):
    """Shines in the light of its group and is dark in the others."""
    m = Material(name)
    light = m.n("Emission", i_Color=(*colour, 1), i_Strength=m.math("MULTIPLY", m.switch(group), strength))
    m.n("OutputAOV", aov_name="colour", v0=colour)
    m.tree.links.new(light.outputs[0], m.n("OutputMaterial").inputs[0])
    return m.material


def shaded(m, colour, dark, light, edge=.55, reach=.9):
    """What a painter adds at the end: violet in the corners, bright worn edges."""
    open_ = m.n("AmbientOcclusion", samples=8, i_Distance=reach * worn["corner"]).outputs["AO"]
    colour = m.mix(m.spread(open_, .15, .75, .78, 0), colour, tuple(a * .30 + b * .10 for a, b in zip(dark, (.30, .08, .55))))
    near = m.n("AmbientOcclusion", samples=8, inside=True, i_Distance=worn["edge"]).outputs["AO"]
    ragged = m.math("ADD", near, m.math("MULTIPLY", m.math("SUBTRACT", m.noise(11, 4, .65), .5), .55))
    return m.mix(m.spread(ragged, .35, .80, edge, 0), colour, tuple(min(1, part * 1.35 + .06) for part in light))


def dabs(m, colour, scale, strength, at=None):
    """Strokes of the brush: spots of a lighter and of a darker tone with firm borders."""
    first, second = m.noise(scale, 3, .55, at, .7), m.noise(scale * 1.9, 3, .55, at, 1.1)
    colour = m.mix(m.spread(first, .54, .60, 0, strength), colour, m.n("HueSaturation", i_Hue=.485, i_Value=1.45, i_Color=colour).outputs[0])
    return m.mix(m.spread(second, .56, .63, 0, strength), colour, m.n("HueSaturation", i_Hue=.53, i_Saturation=1.1, i_Value=.58, i_Color=colour).outputs[0])


def painted(name, dark, middle, light, scale=1.0, rough=.72, streak=.35, edge=.55, bump=.35, along=2, detail=.5):
    """As if painted by hand: few soft tones, strokes of the brush over them."""
    m = Material(name)
    stretch = [2.2 * scale] * 3
    stretch[along] = .35 * scale
    broad = m.noise(.55 * scale, 3, .5, twist=.8)
    lines = m.noise(1.0, 4, .55, m.n("Mapping", i_Vector=m.place(), i_Scale=tuple(stretch)).outputs[0], .6)
    tone = m.math("ADD", m.math("MULTIPLY", broad, 1 - streak), m.math("MULTIPLY", lines, streak))
    colour = dabs(m, m.ramp(tone, [(.32, dark), (.50, middle), (.68, light)]), 5 * scale, detail)
    height = m.math("ADD", tone, m.math("MULTIPLY", m.noise(6 * scale, 4, .55), .25))
    return m.finish(shaded(m, colour, dark, light, edge), rough, 0, m.bump(height, bump, .10), .28)


def rocky(name, dark, middle, light, scale=1.0, moss=0.0, edge=.7, drip=0.0):
    """Painted rock: layers, cracks with a bright lower lip, chips, and moss where it is level or damp."""
    m = Material(name)
    at = m.place()
    bent = m.n("VectorMath", operation="ADD", v0=at, v1=m.n("VectorMath", operation="SCALE", v0=m.n("TexNoise", i_Vector=at, i_Scale=1.3 * scale).outputs[1], i_Scale=.5 / scale).outputs[0]).outputs[0]
    broad = m.noise(.6 * scale, 4, .55, twist=.8)
    layers = m.noise(1.0, 4, .6, m.n("Mapping", i_Vector=bent, i_Scale=(.5 * scale, .5 * scale, 2.8 * scale)).outputs[0])
    tone = m.math("ADD", m.math("MULTIPLY", broad, .55), m.math("MULTIPLY", layers, .45))
    colour = dabs(m, m.ramp(tone, [(.32, dark), (.50, middle), (.68, light)]), 4.5 * scale, .55)
    colour = m.mix(m.spread(m.noise(.35 * scale, 2, .5), .52, .62, 0, .35), colour, tuple(a * b * 1.3 for a, b in zip(middle, (1.25, .85, 1.0))))
    height = m.math("ADD", tone, m.math("MULTIPLY", m.noise(7 * scale, 5, .6), .35))
    for size, wide, strength in ((.95 * scale, .030, .9), (2.6 * scale, .040, .55)):
        def line(shift):
            moved = m.n("VectorMath", operation="ADD", v0=bent, v1=(0, 0, shift)).outputs[0]
            return m.spread(m.n("TexVoronoi", feature="DISTANCE_TO_EDGE", i_Vector=moved, i_Scale=size, i_Randomness=1.0).outputs["Distance"], .002, wide, 1, 0)
        some = m.spread(m.noise(1.1 * scale, 3, .5), .42, .58)
        here = m.math("MULTIPLY", line(0), some)
        colour = m.mix(m.math("MULTIPLY", m.math("MULTIPLY", line(.035 / scale), some), strength * .55), colour, tuple(min(1, part * 1.25) for part in light))
        colour = m.mix(m.math("MULTIPLY", here, strength), colour, tuple(part * .35 for part in dark))
        height = m.math("SUBTRACT", height, m.math("MULTIPLY", here, .55 * strength))
    colour = shaded(m, colour, dark, light, edge)
    if moss or drip:
        up = m.n("SeparateXYZ", v0=m.n("NewGeometry").outputs["Normal"]).outputs[2]
        patches = m.math("ADD", m.math("MULTIPLY", m.noise(1.1 * scale, 3, .5), 1.1), m.math("MULTIPLY", m.noise(4.5 * scale, 4, .62), .5))
        where = m.math("MULTIPLY", m.spread(m.math("ADD", up, patches), 1.78, 1.90), moss)
        if drip:
            high = m.n("SeparateXYZ", v0=at).outputs[2]
            runs = m.noise(1.0, 3, .5, m.n("Mapping", i_Vector=at, i_Scale=(2.4, 2.4, .25)).outputs[0])
            where = m.math("MAXIMUM", where, m.spread(m.math("ADD", high, m.math("MULTIPLY", runs, 5.0)), drip + 3.6, drip + 4.3, 0, .85))
        green = dabs(m, m.mix(m.spread(m.noise(6, 4, .6), .35, .65), (.030, .115, .018), (.16, .34, .030)), 14, .7)
        colour = m.mix(where, colour, green)
        height = m.math("ADD", height, m.math("MULTIPLY", where, .5))
    return m.finish(colour, .74, 0, m.bump(height, .6, .10), .28)


def timber(name, dark, middle, light, scale=1.0, along=0, edge=.6, rough=.6):
    """Painted wood: grain that flows around knots, dark lines with a bright one beside them."""
    m = Material(name)
    # Every board has its own piece of the trunk.
    own = m.n("VectorMath", operation="SCALE", v0=m.n("CombineXYZ", v0=m.n("ObjectInfo").outputs["Random"], v1=m.n("ObjectInfo").outputs["Random"], v2=m.n("ObjectInfo").outputs["Random"]).outputs[0], i_Scale=37).outputs[0]
    at = m.n("VectorMath", operation="ADD", v0=m.n("TexCoord").outputs["Object"], v1=own).outputs[0]
    stretch = [2.6 * scale] * 3
    stretch[along] = .42 * scale
    long = m.n("Mapping", i_Vector=at, i_Scale=tuple(stretch)).outputs[0]
    flow = m.noise(.8, 3, .5, long, .5)
    knots = m.n("TexVoronoi", i_Vector=long, i_Scale=.8, i_Randomness=1.0).outputs["Distance"]
    swirl = m.math("MULTIPLY", m.spread(knots, 0, .34, 1, 0), 2.4)
    rings = m.math("SINE", m.math("MULTIPLY", m.math("ADD", flow, m.math("MULTIPLY", swirl, .10)), 64))
    fine = m.noise(5, 4, .6, long)
    colour = dabs(m, m.ramp(m.math("ADD", m.math("MULTIPLY", flow, .7), m.math("MULTIPLY", fine, .3)), [(.33, dark), (.50, middle), (.66, light)]), 2.2, .45, long)
    colour = m.mix(m.spread(rings, .55, .95, 0, .60), colour, tuple(part * .55 for part in dark))
    colour = m.mix(m.spread(rings, -.95, -.60, .35, 0), colour, tuple(min(1, part * 1.2) for part in light))
    colour = m.mix(m.spread(knots, .05, .10, .85, 0), colour, tuple(part * .4 for part in dark))
    height = m.math("ADD", m.math("MULTIPLY", rings, -.18), m.math("MULTIPLY", fine, .4))
    return m.finish(shaded(m, colour, dark, light, edge, .5), rough, 0, m.bump(height, .45, .03), .30)


def bark_material(name, dark, middle, light):
    """Deep winding furrows with bright ridges."""
    m = Material(name)
    at = m.place()
    long = m.n("Mapping", i_Vector=at, i_Scale=(1.25, 1.25, .20)).outputs[0]
    flow = m.noise(1.0, 4, .55, long, 1.6)
    ridges = m.math("ABSOLUTE", m.math("SINE", m.math("MULTIPLY", flow, 25)))
    colour = dabs(m, m.ramp(m.math("ADD", m.math("MULTIPLY", ridges, .6), m.math("MULTIPLY", m.noise(.6, 3, .5), .4)), [(.18, dark), (.50, middle), (.86, light)]), 4, .45, long)
    colour = m.mix(m.spread(ridges, .04, .20, .9, 0), colour, tuple(part * .4 for part in dark))
    return m.finish(shaded(m, colour, dark, light, .4), .78, 0, m.bump(m.math("ADD", ridges, m.math("MULTIPLY", m.noise(9, 4, .6), .3)), .9, .10), .22)


def velvet(name, dark, middle, light):
    """The top of a crown: soft, with strands that run down from its middle."""
    m = Material(name)
    x, y, z = m.n("SeparateXYZ", v0=m.n("TexCoord").outputs["Object"]).outputs
    turn = m.math("ARCTAN2", y, x)
    flow = m.n("CombineXYZ", v0=m.math("MULTIPLY", m.math("COSINE", turn), 5), v1=m.math("MULTIPLY", m.math("SINE", turn), 5), v2=m.math("MULTIPLY", z, .35)).outputs[0]
    strands, broad = m.noise(2.2, 4, .6, flow, .3), m.noise(.55, 3, .5, twist=.5)
    colour = m.ramp(m.math("ADD", m.math("MULTIPLY", strands, .55), m.math("MULTIPLY", broad, .45)), [(.34, dark), (.50, middle), (.68, light)])
    colour = dabs(m, colour, 3.2, .45, flow)
    face = m.n("LayerWeight", i_Blend=.30).outputs["Facing"]
    colour = m.mix(m.math("MULTIPLY", face, .55), colour, light)
    m.n("OutputAOV", aov_name="marks", v0=(.30, 0, 0))
    return m.finish(shaded(m, colour, dark, light, .15, 1.6), .85, 0, m.bump(strands, .5, .10), .12)


def shaggy(name, dark, middle, light, veins=True, wind=1.0):
    """Leaves of a tree or of overhanging grass: darker where they begin, bright at their ends. How much `wind`
    moves them goes into the red of the marks."""
    m = Material(name)
    tone = m.math("ADD", m.math("MULTIPLY", m.n("Attribute", attribute_name="vein").outputs["Fac"], .85), m.math("MULTIPLY", m.math("SUBTRACT", m.noise(1.4, 3, .5), .5), .5))
    colour = m.ramp(tone, [(.10, dark), (.48, middle), (.92, light)])
    if veins:
        across, along = m.n("SeparateXYZ", v0=m.n("TexCoord").outputs["UV"]).outputs[:2]
        off = m.math("ABSOLUTE", m.math("SUBTRACT", across, .5))
        ribs = m.math("SINE", m.math("MULTIPLY", m.math("SUBTRACT", along, m.math("MULTIPLY", off, .22)), 95))
        colour = m.mix(m.math("MULTIPLY", m.spread(ribs, .2, .9, 0, .38), m.spread(off, .06, .2)), colour, dark)
        colour = m.mix(m.spread(off, .30, .50, 0, .45), colour, dark)
        colour = m.mix(m.spread(off, .025, .07, .75, 0), colour, tuple(min(1, part * 1.25 + .05) for part in light))
    material = m.finish(colour, .55, 0, None, .32)
    through = m.n("BsdfTranslucent", i_Color=m.mix(.5, colour, light))
    both = m.n("MixShader", v0=.35, v1=m.surface.outputs[0], v2=through.outputs[0])
    m.tree.links.new(both.outputs[0], next(node for node in m.tree.nodes if node.type == "OUTPUT_MATERIAL").inputs[0])
    far = m.math("MULTIPLY", m.n("SeparateXYZ", v0=m.n("TexCoord").outputs["UV"]).outputs[1], wind) if veins else m.math("MULTIPLY", m.n("Attribute", attribute_name="vein").outputs["Fac"], wind)
    m.n("OutputAOV", aov_name="marks", v0=m.n("CombineXYZ", v0=far, v1=0, v2=0).outputs[0])
    return material


def leaf_green(name, dark, light):
    m = Material(name)
    tone = m.math("MULTIPLY", m.math("ADD", m.n("ObjectInfo").outputs["Random"], m.noise(2.2, 3, .5)), .6)
    colour = m.mix(tone, dark, light)
    colour = m.mix(m.math("MULTIPLY", m.n("Attribute", attribute_name="vein").outputs["Fac"], .4), colour, (.42, .50, .16))
    material = m.finish(colour, .42, specular=.4)
    through = m.n("BsdfTranslucent", i_Color=m.mix(.45, colour, (.50, .62, .06)))
    both = m.n("MixShader", v0=.35, v1=m.surface.outputs[0], v2=through.outputs[0])
    output = next(node for node in m.tree.nodes if node.type == "OUTPUT_MATERIAL")
    m.tree.links.new(both.outputs[0], output.inputs[0])
    return material


def link(thing, parent=None):
    bpy.context.collection.objects.link(thing)
    thing.parent = parent
    return thing


def empty(name, at, degrees=0):
    thing = link(bpy.data.objects.new(name, None))
    thing.location, thing.rotation_euler = at, (0, 0, math.radians(degrees))
    return thing


def lamp(kind, at, colour, power, size, look=None, group="sun"):
    data = bpy.data.lights.new(group, kind)
    data.color, data.energy = colour, power
    if kind == "AREA":
        data.shape, data.size = "DISK", size
    elif kind == "SPOT":
        data.spot_size, data.spot_blend, data.shadow_soft_size = math.radians(size), .6, .3
    else:
        data.shadow_soft_size = size
    thing = link(bpy.data.objects.new(group, data))
    thing.location = at
    if look is not None:
        thing.rotation_euler = (Vector(look) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    lamps.append((thing, group, power))
    return thing


def mesh(name, points, faces, material, smooth=True, uv=None, vein=None, parent=None, add=True):
    points, faces = np.asarray(points, "float32"), np.asarray(faces, "int32")
    data = bpy.data.meshes.new(name)
    data.vertices.add(len(points))
    data.vertices.foreach_set("co", points.ravel())
    data.loops.add(faces.size)
    data.loops.foreach_set("vertex_index", faces.ravel())
    data.polygons.add(len(faces))
    data.polygons.foreach_set("loop_start", np.arange(0, faces.size, faces.shape[1], dtype="int32"))
    data.update(calc_edges=True)
    data.polygons.foreach_set("use_smooth", np.full(len(faces), smooth))
    if uv is not None:
        data.uv_layers.new(name="uv").data.foreach_set("uv", np.asarray(uv, "float32")[faces.ravel()].ravel())
    if vein is not None:
        data.attributes.new("vein", "FLOAT", "POINT").data.foreach_set("value", np.asarray(vein, "float32"))
    data.materials.append(material)
    return link(bpy.data.objects.new(name, data), parent) if add else data


def grid(across, down, closed=False):
    first = np.arange((down - 1) * across).reshape(down - 1, across)
    first = first if closed else first[:, :-1]
    beside = first // across * across + (first % across + 1) % across
    return np.stack([first, beside, beside + across, first + across], -1).reshape(-1, 4)


def lathe(name, profile, material, steps=72, parent=None, at=(0, 0, 0), smooth=True, turned=(0, 0, 0)):
    angle, profile = np.linspace(0, 2 * np.pi, steps, endpoint=False), np.array(profile, float)
    x, y = profile[:, :1] * np.cos(angle), profile[:, :1] * np.sin(angle)
    z = np.repeat(profile[:, 1:], steps, 1)
    thing = mesh(name, np.stack([x, y, z], -1).reshape(-1, 3), grid(steps, len(profile), True), material, smooth,
                 parent=parent)
    thing.location, thing.rotation_euler = at, turned
    if smooth:
        thing.modifiers.new("edges", "EDGE_SPLIT").split_angle = math.radians(38)
    return thing


BOX = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]


def box(name, size, at, material, parent=None, round_=.05, steps=4, turned=(0, 0, 0)):
    x, y, z = (part / 2 for part in size)
    thing = mesh(name, [(a, b, c) for a in (-x, x) for b in (-y, y) for c in (-z, z)], BOX, material, False,
                 parent=parent)
    thing.location, thing.rotation_euler = at, turned
    if round_:
        bevel = thing.modifiers.new("bevel", "BEVEL")
        bevel.width, bevel.segments = round_, steps
        thing.data.polygons.foreach_set("use_smooth", [True] * 6)
        thing.modifiers.new("normals", "WEIGHTED_NORMAL")
    return thing


def tube(points, radius, material, parent=None, closed=False):
    curve = bpy.data.curves.new("tube", "CURVE")
    curve.dimensions, curve.bevel_depth, curve.bevel_resolution, curve.resolution_u = "3D", radius, 4, 8
    line = curve.splines.new("BEZIER")
    line.bezier_points.add(len(points) - 1)
    for bend, point in zip(line.bezier_points, points):
        bend.co, bend.handle_left_type, bend.handle_right_type = point, "AUTO", "AUTO"
    line.use_cyclic_u = closed
    curve.materials.append(material)
    return link(bpy.data.objects.new("tube", curve), parent)


def dome(radius, high=.5, steps=10):
    """The head of a rivet or a nail, for many()."""
    rings = [(radius * math.cos(a), radius * high * math.sin(a)) for a in np.linspace(0, math.pi / 2 - .15, 4)]
    angle = np.linspace(0, 2 * np.pi, steps, endpoint=False)
    points = [(r * math.cos(a), r * math.sin(a), z) for r, z in rings for a in angle]
    top = len(points) - steps
    return points, [*map(tuple, grid(steps, len(rings), True)), *[(top, top + i, top + i + 1, top + i + 1) for i in range(1, steps - 1)]]


def many(name, shape, places, material, parent=None):
    """One mesh of the same small thing at all these places, each a point and how it is turned."""
    points, faces = np.array(shape[0], float), np.array(shape[1])
    turned = [points @ np.array(Euler(angles).to_matrix()).T + np.array(at) for at, angles in places]
    return mesh(name, np.concatenate(turned), np.concatenate([faces + i * len(points) for i in range(len(places))]), material,
                len(points) > 8, parent=parent)


def broad_leaf(name, material, seed, length=2.6, width=.36, droop=.8):
    own, points, faces, vein, steps = random.Random(seed), [], [], [], 22
    for i in range(steps + 1):
        t = i / steps
        half = width * length * math.sin(math.pi * t ** .75) ** .8
        for side in (-1, -.5, 0, .5, 1):
            torn = 1 - (.28 * own.random() if abs(side) == 1 and i % 3 == 0 else 0)
            points.append((length * (t + abs(side) * .05), side * half * torn,
                           length * (.25 * t - droop * t * t * .5) + abs(side) * half * .25 * (1 - abs(side))))
            vein.append(1 if side == 0 else .25 * (i % 2))
    for i in range(steps):
        faces += [(5 * i + k, 5 * i + k + 1, 5 * i + k + 6, 5 * i + k + 5) for k in range(4)]
    return mesh(name, points, faces, material, vein=vein, add=False)


def put(data, at, turned, scale):
    thing = link(bpy.data.objects.new("leaf", data))
    thing.location, thing.rotation_euler, thing.scale = at, turned, (scale,) * 3
    return thing


def ball(at, radii, material, turned=(0, 0, 0), parent=None, steps=40):
    """An ellipsoid."""
    profile = [(max(.0005, math.sin(math.pi * i / 23)), -math.cos(math.pi * i / 23)) for i in range(24)]
    thing = lathe("ball", profile, material, steps, parent, at, True, turned)
    thing.scale = radii
    return thing


def spline(control, count):
    """`count` points on a smooth line through these."""
    out = []
    for n in range(count):
        t = n / (count - 1) * (len(control) - 1)
        i = min(int(t), len(control) - 2)
        a, b, c, d = control[max(i - 1, 0)], control[i], control[i + 1], control[min(i + 2, len(control) - 1)]
        f = t - i
        out.append(.5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f * f + (3 * b - a - 3 * c + d) * f ** 3))
    return out


def horn(control, rings, material, parent, round_=40):
    """A ringed horn: `control` holds points with the thickness as a fourth number."""
    count = rings * 9 + 1
    line = spline([Vector(c[:3]) for c in control], count)
    thick = spline([Vector((c[3], 0, 0)) for c in control], count)
    points, tone, side = [], [], None
    for i in range(count):
        ahead = (line[min(i + 1, count - 1)] - line[max(i - 1, 0)]).normalized()
        side = ahead.cross(Vector((0, 1, 0))).normalized() if side is None else (side - ahead * side.dot(ahead)).normalized()
        up = side.cross(ahead)
        f = (i % 9) / 8
        reach = thick[i].x * (1.075 - .15 * f ** .8) * (1 + .02 * noise.noise(Vector((i * .3, 0, 0))))
        for k in range(round_):
            a = 2 * math.pi * k / round_
            points.append(tuple(line[i] + (side * math.cos(a) + up * math.sin(a)) * reach))
            tone.append(i / (count - 1))
    thing = mesh("horn", points, grid(round_, count, True), material, vein=tone, parent=parent)
    thing.modifiers.new("edges", "EDGE_SPLIT").split_angle = math.radians(40)
    return thing, line, thick


def strips(places, material, seed, wide=.20, parent=None):
    """Hanging leaves: each begins at a point, goes out along a direction and then falls. `places` holds the
    point, the way out, how far it falls and how bright it is."""
    own, points, faces, tone, uv, steps = random.Random(seed), [], [], [], [], 8
    for at, out, fall, bright in places:
        at, out = Vector(at), Vector(out)
        across = out.cross(Vector((0, 0, 1))).normalized()
        half, bend, first = wide * own.uniform(.7, 1.25), own.uniform(-.18, .18), len(points)
        for i in range(steps):
            t = i / (steps - 1)
            middle = at + out * (fall * .34 * math.sin(min(1, t * 1.25) * math.pi / 2)) + Vector((0, 0, .10 * math.sin(t * math.pi) - fall * t ** 1.7)) + across * (bend * t * t * fall)
            narrow = half * (1 - t ** 2.4) ** .8 * min(1, .25 + t * 5) + .004
            fold = out * (.30 * narrow)
            points += [tuple(middle - across * narrow), tuple(middle + fold), tuple(middle + across * narrow)]
            tone += [bright * .75 + .25 * t] * 3
            uv += [(0, t), (.5, t), (1, t)]
        for i in range(steps - 1):
            a = first + 3 * i
            faces += [(a, a + 1, a + 4, a + 3), (a + 1, a + 2, a + 5, a + 4)]
    return mesh("strips", points, faces, material, vein=tone, uv=uv, parent=parent)


def tufts(places, material, seed):
    """Curls of long grass."""
    own, points, faces, tone, steps = random.Random(seed), [], [], [], 7
    for at, size, turn, curl in places:
        out, across, first = Vector((math.cos(turn), math.sin(turn), 0)), Vector((-math.sin(turn), math.cos(turn), 0)), len(points)
        half, bright = .030 * size + .012, own.uniform(-.15, .15)
        for i in range(steps):
            t = i / (steps - 1)
            middle = Vector(at) + out * (size * (.10 * t + curl * t * t * .75)) + Vector((0, 0, size * (t - curl * .55 * t ** 3)))
            narrow = half * (1 - t ** 2) ** .7 + .002
            points += [tuple(middle - across * narrow), tuple(middle + across * narrow)]
            tone += [t + bright] * 2
        faces += [(first + 2 * i, first + 2 * i + 1, first + 2 * i + 3, first + 2 * i + 2) for i in range(steps - 1)]
    return mesh("grass", points, faces, material, vein=tone)


def curl(m, at, size, turn, side, material, thick=.07):
    """A shoot that rolls up at its end."""
    points, flat = [], Vector((math.cos(turn), math.sin(turn), 0))
    for i in range(9):
        t = i / 8
        points.append(Vector(at) + flat * (.16 * size * math.sin(t * 2.4)) * side + Vector((0, 0, size * t)))
    middle = points[-1] + flat * (.26 * size * side)
    for i in range(1, 16):
        a, reach = math.pi - i * .52, .26 * size * (1 - i / 17)
        points.append(middle + flat * (math.cos(a) * reach * side) + Vector((0, 0, math.sin(a) * reach)))
    shoot = tube(points, thick * size, material)
    for i, point in enumerate(shoot.data.splines[0].bezier_points):
        point.radius = 1.15 - .75 * i / len(points)
    return shoot


def mushroom(m, at, size, lean, turn, cap):
    turned = Euler((lean, 0, turn))
    lathe("stalk", [(0, 0), (.12 * size, 0), (.08 * size, .12 * size), (.07 * size, .30 * size), (.09 * size, .40 * size), (.06 * size, .44 * size), (.06 * size, .62 * size),
                    (0, .66 * size)], m["stalk"], 20, at=at, turned=turned)
    lathe("cap", [(.06 * size, .56 * size), (.30 * size, .50 * size), (.42 * size, .50 * size), (.44 * size, .57 * size), (.38 * size, .70 * size), (.27 * size, .82 * size), (.14 * size, .91 * size), (0, .95 * size)],
          m[cap], 40, at=at, turned=turned)


def crystal(at, lean, length, radius, seed, material):
    own, sides, points = random.Random(seed), 6, []
    off, reach = own.uniform(0, 1), [own.uniform(.85, 1.15) for _ in range(6)]
    for t, r in ((-.1, .72), (.10, .92), (.74, 1.0)):
        for k in range(sides):
            a = 2 * math.pi * (k + off) / sides
            points.append((radius * r * reach[k] * math.cos(a), radius * r * reach[k] * math.sin(a), length * (t + (own.uniform(-.05, .05) if t > .5 else 0))))
    points.append((radius * own.uniform(-.3, .3), radius * own.uniform(-.3, .3), length))
    faces = [*map(tuple, grid(sides, 3, True)), *[(12 + k, 12 + (k + 1) % sides, 18, 18) for k in range(sides)]]
    thing = mesh("crystal", points, faces, material, False)
    bevel = thing.modifiers.new("bevel", "BEVEL")
    bevel.width, bevel.segments = radius * .05, 2
    thing.location, thing.rotation_euler = at, lean
    return thing


def fractal(points, scale, octaves=5, offset=0.0, ridged=False):
    shift, out = Vector((offset, offset * 1.7, -offset)), np.empty(len(points))
    for i, point in enumerate(points):
        at = Vector(point) * scale + shift
        out[i] = noise.ridged_multi_fractal(at, .9, 2.1, octaves, 1.0, 2.0) - 1 if ridged else noise.fractal(at, .8, 2.1, octaves)
    return out
