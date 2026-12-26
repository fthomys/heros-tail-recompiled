#include "shaders.h"

#include <stdio.h>

/* Vertex programs, four dwords an instruction. The fields are described in the
 * toolkit's interpreter (nv2a_vsh_interp.c), whose results this repeats. */

enum { SOURCE_TEMP = 1, SOURCE_INPUT = 2, SOURCE_CONSTANT = 3 };
enum { VIEWPORT_OFFSET = 96 - 37 };
enum { OUTPUT_POSITION = 0, OUTPUT_POINT_SIZE = 6, OUTPUTS = 13 };
enum { VECTOR_ARL = 13 };

static uint32_t field(const uint32_t *instruction, int dword, int bit, int width)
{
    return instruction[dword] >> bit & ((1u << width) - 1);
}

uint32_t vertex_program_length(const uint32_t (*program)[4], uint32_t start)
{
    for (uint32_t slot = start; slot < VERTEX_PROGRAM_SLOTS; slot++)
        if (field(program[slot], 3, 0, 1))
            return slot - start + 1;
    return 0;
}

uint32_t vertex_program_inputs(const uint32_t (*program)[4], uint32_t start)
{
    uint32_t count = vertex_program_length(program, start), inputs = 0;

    for (uint32_t i = 0; i < count; i++) {
        const uint32_t *ins = program[start + i];

        if (field(ins, 2, 26, 2) == SOURCE_INPUT || field(ins, 2, 11, 2) == SOURCE_INPUT
            || field(ins, 3, 28, 2) == SOURCE_INPUT)
            inputs |= 1u << field(ins, 1, 9, 4);
    }
    return inputs;
}

/* Whether Direct3D's own transform to the screen is in it, which moves everything by 17/32 of a pixel. */
static int is_moved(const uint32_t (*program)[4], uint32_t start, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t *ins = program[start + i];

        if (field(ins, 1, 13, 8) == VIEWPORT_OFFSET
            && (field(ins, 2, 26, 2) == SOURCE_CONSTANT || field(ins, 2, 11, 2) == SOURCE_CONSTANT
                || field(ins, 3, 28, 2) == SOURCE_CONSTANT))
            return 1;
    }
    return 0;
}

static const char *const helpers =
    /* Anything times 0 is 0, infinity too. */
    "vec4 mul(vec4 a, vec4 b) {\n"
    "    return mix(a * b, vec4(0.0), equal(min(abs(a), abs(b)), vec4(0.0)));\n"
    "}\n"
    "float sum3(vec4 v) { return v.x + v.y + v.z; }\n"
    "float sum4(vec4 v) { return v.x + v.y + v.z + v.w; }\n"
    "float infinity() { return uintBitsToFloat(0x7F800000u); }\n"
    "vec4 rcp(float x) { return vec4(x == 0.0 ? infinity() : 1.0 / x); }\n"
    "vec4 rcc(float x) {\n"
    "    float r = rcp(x).x;\n"
    "    float size = clamp(abs(r), 5.42101e-20, 1.884467e19);\n"
    "    return vec4(r < 0.0 ? -size : size);\n"
    "}\n"
    "vec4 rsq(float x) { return vec4(x == 0.0 ? infinity() : inversesqrt(abs(x))); }\n"
    "vec4 expp(float x) { return vec4(exp2(floor(x)), x - floor(x), exp2(x), 1.0); }\n"
    "vec4 logp(float x) {\n"
    "    if (x == 0.0)\n"
    "        return vec4(-infinity(), 1.0, -infinity(), 1.0);\n"
    "    float l = log2(abs(x));\n"
    "    return vec4(floor(l), abs(x) / exp2(floor(l)), l, 1.0);\n"
    "}\n"
    "vec4 lit(vec4 s) {\n"
    "    float power = clamp(s.w, -127.9961, 127.9961);\n"
    "    return vec4(1.0, max(s.x, 0.0),\n"
    "                s.x > 0.0 ? pow(max(s.y, 0.0), power) : 0.0, 1.0);\n"
    "}\n"
    /* Not "constant": Metal has that as a keyword, and SPIRV-Cross keeps the name. */
    "vec4 indexed(int i) { return c[i >= 0 && i < 192 ? i : 0]; }\n"
    "float fog_factor(float d) {\n"
    "    int mode = int(fog.z);\n"
    "    float f;\n"
    "    if (fog.w == 0.0)\n"
    "        return 1.0;\n"
    "    if (isinf(d))\n"
    "        return mode >= 1 && mode <= 3 ? 0.0 : 1.0;\n"
    "    if (mode == 0 || mode == 2)\n"
    "        f = fog.x + exp2(d * fog.y * 16.0) - 1.5;\n"
    "    else if (mode == 1 || mode == 3)\n"
    "        f = fog.x + exp2(-d * d * fog.y * fog.y * 32.0) - 1.5;\n"
    "    else\n"
    "        f = fog.x + d * fog.y - 1.0;\n"
    "    if (mode >= 2 && mode <= 4)\n"
    "        f = abs(f);\n"
    "    return isnan(f) ? 1.0 : clamp(f, 0.0, 1.0);\n"
    "}\n";

static const char *const vector_operations[16] = {
    [1] = "a", [2] = "mul(a, b)", [3] = "a + s", [4] = "mul(a, b) + s",
    [5] = "vec4(sum3(mul(a, b)))", [6] = "vec4(sum3(mul(a, b)) + b.w)",
    [7] = "vec4(sum4(mul(a, b)))", [8] = "vec4(1.0, a.y * b.y, a.z, b.w)",
    [9] = "min(a, b)", [10] = "max(a, b)", [11] = "vec4(lessThan(a, b))",
    [12] = "vec4(greaterThanEqual(a, b))"
};
static const char *const scalar_operations[8] = {
    [1] = "s", [2] = "rcp(s.x)", [3] = "rcc(s.x)", [4] = "rsq(s.x)",
    [5] = "expp(s.x)", [6] = "logp(s.x)", [7] = "lit(s)"
};

static void mask_text(char out[6], uint32_t mask)
{
    int length = 0;

    out[length++] = '.';
    for (int i = 0; i < 4; i++)
        if (mask & 8u >> i)
            out[length++] = "xyzw"[i];
    out[length] = 0;
}

static void source_text(char *out, size_t size, const uint32_t *ins, int which)
{
    uint32_t negative, swizzle, kind, index, constant = field(ins, 1, 13, 8);
    char base[40];

    switch (which) {
    case 0:
        negative = field(ins, 1, 8, 1);
        swizzle = field(ins, 1, 0, 8);
        kind = field(ins, 2, 26, 2);
        index = field(ins, 2, 28, 4);
        break;
    case 1:
        negative = field(ins, 2, 25, 1);
        swizzle = field(ins, 2, 17, 8);
        kind = field(ins, 2, 11, 2);
        index = field(ins, 2, 13, 4);
        break;
    default:
        negative = field(ins, 2, 10, 1);
        swizzle = field(ins, 2, 2, 8);
        kind = field(ins, 3, 28, 2);
        index = field(ins, 2, 0, 2) << 2 | field(ins, 3, 30, 2);
        break;
    }
    if (kind == SOURCE_TEMP)
        snprintf(base, sizeof base, "r[%u]", index <= 12 ? index : 0);
    else if (kind == SOURCE_INPUT)
        snprintf(base, sizeof base, "v%u", field(ins, 1, 9, 4));
    else if (field(ins, 3, 1, 1))
        snprintf(base, sizeof base, "indexed(a0 + %u)", constant);
    else
        snprintf(base, sizeof base, "c[%u]", constant < VERTEX_CONSTANTS ? constant : 0);
    snprintf(out, size, "%s%s.%c%c%c%c", negative ? "-" : "", base,
             "xyzw"[swizzle >> 6 & 3], "xyzw"[swizzle >> 4 & 3],
             "xyzw"[swizzle >> 2 & 3], "xyzw"[swizzle & 3]);
}

static void write_output(Text *out, const uint32_t *ins, int vector_known, int scalar_known)
{
    uint32_t mask_bits = field(ins, 3, 12, 4), output = field(ins, 3, 3, 8);
    int from_scalar = (int)field(ins, 3, 2, 1);
    char mask[6];

    if (!mask_bits)
        return;
    if (!field(ins, 3, 11, 1)) {
        fprintf(stderr, "[GPU] a vertex program writes constant %u, not supported\n", output);
        return;
    }
    if (!(from_scalar ? scalar_known : vector_known) || output >= OUTPUTS)
        return;
    mask_text(mask, mask_bits);
    if (output == OUTPUT_POSITION)
        text_add(out, "        r[12]%s = %s%s;\n", mask, from_scalar ? "i" : "m", mask);
    else
        text_add(out, "        o[%u]%s = %s%s;\n", output, mask, from_scalar ? "i" : "m", mask);
}

static void write_instruction(Text *out, const uint32_t *ins)
{
    uint32_t vector = field(ins, 1, 21, 4), scalar = field(ins, 1, 25, 3);
    uint32_t vector_mask = field(ins, 3, 24, 4), scalar_mask = field(ins, 3, 16, 4);
    uint32_t temp = field(ins, 3, 20, 4);
    /* Paired with a vector operation, the scalar one can only write r1. */
    uint32_t scalar_temp = vector ? 1 : temp;
    int used[3] = {
        vector != 0,
        vector == 2 || (vector >= 4 && vector <= 12),
        scalar != 0 || vector == 3 || vector == 4
    };
    char text[80];

    text_add(out, "    {\n");
    /* Both halves read before either writes. */
    for (int i = 0; i < 3; i++) {
        if (!used[i])
            continue;
        source_text(text, sizeof text, ins, i);
        text_add(out, "        vec4 %c = %s;\n", "abs"[i], text);
    }
    if (vector == VECTOR_ARL)
        text_add(out, "        a0 = int(floor(a.x + 0.001));\n");
    if (vector_operations[vector])
        text_add(out, "        vec4 m = %s;\n", vector_operations[vector]);
    if (scalar_operations[scalar])
        text_add(out, "        vec4 i = %s;\n", scalar_operations[scalar]);
    if (vector_operations[vector] && vector_mask && temp <= 12) {
        mask_text(text, vector_mask);
        text_add(out, "        r[%u]%s = m%s;\n", temp, text, text);
    }
    if (scalar && scalar_mask && scalar_temp <= 12) {
        mask_text(text, scalar_mask);
        text_add(out, "        r[%u]%s = i%s;\n", scalar_temp, text, text);
    }
    write_output(out, ins, vector_operations[vector] != NULL, scalar != 0);
    text_add(out, "    }\n");
}

void shader_varyings(Text *out, const char *direction, const char *coordinates, int flat)
{
    const char *shading = flat ? "flat " : "";

    text_add(out, "layout(location = 0) %s%s vec4 color0;\n", shading, direction);
    text_add(out, "layout(location = 1) %s%s vec4 color1;\n", shading, direction);
    text_add(out, "layout(location = 2) %s float fog_amount;\n", direction);
    for (int i = 0; i < 4; i++)
        text_add(out, "layout(location = %d) %s vec4 coord%d;\n", 3 + i, coordinates, i);
}

void vertex_shader_write(Text *out, const uint32_t (*program)[4], uint32_t start, int flat)
{
    uint32_t count = vertex_program_length(program, start);
    uint32_t inputs = vertex_program_inputs(program, start);
    int sizes_points = 0;

    for (uint32_t i = 0; i < count; i++) {
        const uint32_t *ins = program[start + i];

        sizes_points |= field(ins, 3, 12, 4) && field(ins, 3, 11, 1)
                        && field(ins, 3, 3, 8) == OUTPUT_POINT_SIZE;
    }
    text_add(out, "#version 450\n"
                  "layout(std140, set = 1, binding = 0) uniform Constants { vec4 c[192]; };\n"
                  "layout(std140, set = 1, binding = 1) uniform Draw {\n"
                  "    vec4 screen;\n    vec4 fog;\n    vec4 point;\n};\n"
                  "out gl_PerVertex { invariant vec4 gl_Position; float gl_PointSize; };\n");
    shader_varyings(out, "out", "out", flat);
    for (int i = 0; i < 16; i++)
        if (inputs & 1u << i)
            text_add(out, "layout(location = %d) in vec4 v%d;\n", i, i);
    text_add(out, "%s\nvoid main() {\n"
                  "    vec4 r[13], o[13];\n"
                  "    int a0 = 0;\n"
                  "    for (int i = 0; i < 13; i++)\n"
                  "        r[i] = vec4(0.0), o[i] = vec4(0.0);\n"
                  "    r[12].w = o[3].w = o[4].w = 1.0;\n"
                  "    o[9].w = o[10].w = o[11].w = o[12].w = 1.0;\n", helpers);
    for (uint32_t i = 0; i < count; i++)
        write_instruction(out, program[start + i]);

    /* The program ends with D3D's own viewport transform and division by w,
     * which are undone here. w is 0 or infinite in what was never projected. */
    /* The chip cuts positions to 1/16 of a pixel. D3D counts on it and moves everything by 17/32: uncut, that is
     * behind the middle of the first pixel, and a picture as large as the screen leaves a row and a column free.
     * Drawn larger or smoother, the edge belongs elsewhere (screen.w). Flat things get 17/32 from the
     * game or not at all: then their edges are between two pixels and stay there. */
    /* Depth is kept upside down, 1 being nearest, in floats, which are finest near 0. For a W buffer it is 1 / w:
     * the card draws that evenly across a triangle, as it cannot draw w, and it puts the same things in front. */
    text_add(out, "    vec4 p = r[12];\n"
                  "    if ((p.w == 0.0 || isinf(p.w)) && floatBitsToInt(p.w) >= 0)\n"
                  "        p.w = 1.0;\n"
                  "    vec2 moved = %s;\n"
                  "    p.xy = floor(p.xy * 16.0) / 16.0 + moved * screen.w;\n"
                  "    gl_Position = vec4((p.x * screen.x - 1.0) * p.w,\n"
                  "                       (1.0 - p.y * screen.y) * p.w,\n"
                  "                       point.z == 0.0 ? (1.0 - (p.z + point.w) * screen.z) * p.w\n"
                  "                       : p.w > 0.0 && p.w < 1.0 ? p.w : 1.0, p.w);\n"
                  "    gl_PointSize = %s * point.y;\n"
                  "    color0 = clamp(o[3], 0.0, 1.0);\n"
                  "    color1 = clamp(o[4], 0.0, 1.0);\n"
                  "    fog_amount = fog_factor(o[5].x);\n"
                  "    coord0 = o[9];\n    coord1 = o[10];\n"
                  "    coord2 = o[11];\n    coord3 = o[12];\n"
                  "}\n", is_moved(program, start, count) ? "vec2(1.0)"
                         : "vec2(lessThan(abs(fract(p.xy) - 17.0 / 32.0), vec2(0.001)))",
             sizes_points ? "o[6].x" : "point.x");
}
