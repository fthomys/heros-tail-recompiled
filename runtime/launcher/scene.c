#include "scene.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../gpu/shader_compiler.h"
#include "../log.h"
#include "art.h"
#include "scene_shaders.h"

/* In the order of the samplers in valley_source. */
enum { PLATE_FIELDS = 8, PLATE_THINGS = 10, PLATES };
static const ArtFile plates[PLATES] = {
    ART_SUN_JPG, ART_GATE_JPG, ART_GLOW_JPG, ART_MOON_JPG, ART_CRYSTAL_JPG, ART_NORMAL_JPG, ART_COLOUR_JPG, ART_MASKS_PNG,
    ART_FIELDS_PNG, ART_LOCKED_JPG, ART_THINGS_PNG
};

/* The block State in scene_shaders.h. */
typedef struct {
    float light[4], pointer[4], view[4], look[4], tints[4][4], gate[4], box[4], eyes[2][4];
} SceneNumbers;

static const float gate[4] = SCENE_GATE, box[4] = SCENE_BOX, eyes[2][4] = SCENE_EYES;

static SDL_Renderer *renderer;
static SDL_GPUDevice *device;
static SDL_GPUTexture *textures[PLATES], *lit, *target;
static SDL_GPUSampler *samplers[2];         /* smooth, exact */
static SDL_GPUGraphicsPipeline *pipelines[2];
static SDL_Texture *picture, *spot;
static int picture_w, picture_h;

/* What the processor asks: which thing is where, and the four fields. */
typedef struct {
    unsigned char *pixels;
    int w, h;
} Map;
static Map things, fields;

/* Pictures are read side by side: one after the other they are most of the time the window takes to open. */
typedef struct {
    ArtFile file;
    int w, h;
    unsigned char *pixels;
    SDL_Thread *thread;
} Reading;

static int SDLCALL read_file(void *of)
{
    Reading *reading = of;

    reading->pixels = art_read(reading->file, 4, &reading->w, &reading->h);
    return 0;
}

static SDL_GPUTexture *upload(const unsigned char *pixels, int w, int h)
{
    const Uint32 size = (Uint32)(4 * w * h);
    const SDL_GPUTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = (Uint32)w, .height = (Uint32)h, .layer_count_or_depth = 1, .num_levels = 1
    };
    const SDL_GPUTransferBufferCreateInfo room = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = size };
    SDL_GPUTexture *texture = SDL_CreateGPUTexture(device, &info);
    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device, &room);
    void *mapped = transfer ? SDL_MapGPUTransferBuffer(device, transfer, false) : NULL;
    SDL_GPUCommandBuffer *commands = texture && mapped ? SDL_AcquireGPUCommandBuffer(device) : NULL;

    if (commands) {
        SDL_GPUCopyPass *copy;

        memcpy(mapped, pixels, size);
        SDL_UnmapGPUTransferBuffer(device, transfer);
        copy = SDL_BeginGPUCopyPass(commands);
        SDL_UploadToGPUTexture(copy, &(SDL_GPUTextureTransferInfo){ .transfer_buffer = transfer },
                               &(SDL_GPUTextureRegion){ .texture = texture, .w = (Uint32)w, .h = (Uint32)h, .d = 1 }, false);
        SDL_EndGPUCopyPass(copy);
        SDL_SubmitGPUCommandBuffer(commands);
    }
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    if (commands)
        return texture;
    SDL_ReleaseGPUTexture(device, texture);
    return NULL;
}

static bool open_shaders(void)
{
    const struct { const char *source; int samplers; SDL_GPUTextureFormat format; } passes[2] = {
        { valley_source, PLATES, SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT },
        { develop_source, 1, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM }
    };
    SDL_GPUSamplerCreateInfo smooth = {
        .min_filter = SDL_GPU_FILTER_LINEAR, .mag_filter = SDL_GPU_FILTER_LINEAR,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR, .max_lod = 16,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    };
    SDL_GPUShader *corner;

    shader_compiler_start();
    corner = shader_compile(device, SDL_GPU_SHADERSTAGE_VERTEX, corner_source, 0, 0);
    for (int i = 0; i < 2 && corner; i++) {
        SDL_GPUShader *shader = shader_compile(device, SDL_GPU_SHADERSTAGE_FRAGMENT, passes[i].source, (Uint32)passes[i].samplers, 1);
        const SDL_GPUColorTargetDescription output = { .format = passes[i].format };

        if (shader)
            pipelines[i] = SDL_CreateGPUGraphicsPipeline(device, &(SDL_GPUGraphicsPipelineCreateInfo){
                .vertex_shader = corner, .fragment_shader = shader, .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
                .target_info = { .color_target_descriptions = &output, .num_color_targets = 1 } });
        SDL_ReleaseGPUShader(device, shader);
    }
    SDL_ReleaseGPUShader(device, corner);
    samplers[0] = SDL_CreateGPUSampler(device, &smooth);
    smooth.min_filter = smooth.mag_filter = SDL_GPU_FILTER_NEAREST;
    smooth.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    samplers[1] = SDL_CreateGPUSampler(device, &smooth);
    if (pipelines[0] && pipelines[1] && samplers[0] && samplers[1])
        return true;
    log_line(LOG_WARN, "launcher", "no light from the graphics card: %s", SDL_GetError());
    return false;
}

/* A soft dot for sparks, glows and shadows. */
static SDL_Texture *open_spot(void)
{
    enum { SIZE = 64 };
    unsigned char pixels[4 * SIZE * SIZE];
    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, SIZE, SIZE);

    for (int i = 0; i < SIZE * SIZE; i++) {
        const float x = (i % SIZE + 0.5f) / SIZE * 2 - 1, y = (i / SIZE + 0.5f) / SIZE * 2 - 1;
        const float light = SDL_max(0.0f, 1 - sqrtf(x * x + y * y));

        memset(pixels + 4 * i, 255, 3);
        pixels[4 * i + 3] = (unsigned char)(255 * light * light);
    }
    if (texture) {
        SDL_UpdateTexture(texture, NULL, pixels, 4 * SIZE);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);
    }
    return texture;
}

/* Without a graphics card for the shaders: the land awake and withered, each developed once, and what is seen through
 * the gate, over a sky of plain colours. */
static struct { SDL_Texture *awake, *withered, *hole; } still;

/* What develop_source does to a colour. */
static unsigned char developed(float c)
{
    c = SDL_clamp(c * (2.51f * c + 0.03f) / (c * (2.43f * c + 0.59f) + 0.14f), 0.0f, 1.0f);
    c = c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - 0.055f;
    return (unsigned char)(255 * c + 0.5f);
}

/* The scale is that of scene_places.h, or less of the light. */
typedef struct { ArtFile file; const char *scale; float share; } Light;

/* What turns in the gate, standing still: white, for the colours of a disc. */
static unsigned char swirl(float x, float y)
{
    const float px = (x - gate[0]) / (gate[2] * 1.15f), py = (y - gate[1]) / (gate[3] * 1.10f), r = hypotf(px, py);
    const float arms = sinf(4 * atan2f(py, px) + 7 * logf(r + 0.16f)) + 0.4f * sinf(9 * atan2f(py, px) + 11 * logf(r + 0.16f));

    return (unsigned char)(255 * SDL_clamp(0.46f + 0.24f * arms + 0.75f * expf(-r * r * 5), 0.10f, 1.0f));
}

/* These lights together; what is solid is in a channel of the masks. */
static SDL_Texture *open_land(const Light *lights, int count, const Map *masks, int channel)
{
    SDL_Surface *land = SDL_CreateSurface(masks->w / 2, masks->h / 2, SDL_PIXELFORMAT_RGBA32);
    float *sum = land ? SDL_calloc((size_t)land->w * land->h, 3 * sizeof *sum) : NULL;
    SDL_Texture *texture = NULL;

    for (int i = 0; sum && i < count; i++) {
        int w, h;
        unsigned char *pixels = art_read(lights[i].file, 3, &w, &h);
        float linear[256];

        for (int k = 0; k < 256; k++)
            linear[k] = powf(k / 255.0f, 2.2f) * (float)SDL_atof(lights[i].scale) * lights[i].share;
        for (int y = 0; pixels && y < land->h; y++)
            for (int x = 0; x < land->w; x++)
                for (int k = 0; k < 3; k++)
                    sum[3 * (y * land->w + x) + k] += linear[pixels[3 * ((size_t)(y * h / land->h) * w + x * w / land->w) + k]];
        art_free(pixels);
    }
    for (int y = 0; sum && y < land->h; y++)
        for (int x = 0; x < land->w; x++) {
            unsigned char *to = (unsigned char *)land->pixels + (size_t)land->pitch * y + 4 * x;

            for (int k = 0; k < 3; k++)
                to[k] = channel == 2 ? swirl((x + 0.5f) * STAGE_W / land->w, (y + 0.5f) * STAGE_H / land->h) : developed(sum[3 * (y * land->w + x) + k]);
            to[3] = masks->pixels[4 * ((size_t)(2 * y) * masks->w + 2 * x) + channel];
        }
    if (sum)
        texture = SDL_CreateTextureFromSurface(renderer, land);
    SDL_free(sum);
    SDL_DestroySurface(land);
    return texture;
}

static bool open_still(void)
{
    static const Light awake[] = { { ART_SUN_JPG, SUN_SCALE, 1 }, { ART_GLOW_JPG, GLOW_SCALE, 1 }, { ART_GATE_JPG, GATE_SCALE, 0.7f } };
    static const Light withered[] = { { ART_MOON_JPG, MOON_SCALE, 1 }, { ART_CRYSTAL_JPG, CRYSTAL_SCALE, 1 } };
    Map masks;

    masks.pixels = art_read(ART_MASKS_PNG, 4, &masks.w, &masks.h);
    things.pixels = art_read(ART_THINGS_PNG, 4, &things.w, &things.h);
    if (masks.pixels) {
        still.awake = open_land(awake, SDL_arraysize(awake), &masks, 0);
        still.withered = open_land(withered, SDL_arraysize(withered), &masks, 1);
        still.hole = open_land(NULL, 0, &masks, 2);
    }
    art_free(masks.pixels);
    return still.awake && still.withered && still.hole && things.pixels;
}

static void draw_sky(const SDL_FRect *stage, float awake)
{
    /* The colours in valley_source, as they come out. */
    static const struct { float at; SDL_FColor night, day; } bands[] = {
        { 0, { 0.10f, 0.08f, 0.20f, 1 }, { 0.28f, 0.26f, 0.70f, 1 } }, { 0.35f, { 0.19f, 0.13f, 0.33f, 1 }, { 0.54f, 0.43f, 0.85f, 1 } },
        { 0.62f, { 0.35f, 0.18f, 0.45f, 1 }, { 0.87f, 0.60f, 0.86f, 1 } }, { 0.84f, { 0.49f, 0.22f, 0.54f, 1 }, { 0.96f, 0.81f, 0.76f, 1 } },
        { 1, { 0.61f, 0.26f, 0.60f, 1 }, { 0.97f, 0.91f, 0.78f, 1 } }
    };
    SDL_Vertex vertices[2 * SDL_arraysize(bands)];
    int indices[6 * SDL_arraysize(bands)], count = 0;

    for (size_t i = 0; i < SDL_arraysize(bands); i++) {
        const SDL_FColor *a = &bands[i].night, *b = &bands[i].day;
        const SDL_FColor colour = { a->r + (b->r - a->r) * awake, a->g + (b->g - a->g) * awake, a->b + (b->b - a->b) * awake, 1 };

        for (int side = 0; side < 2; side++)
            vertices[2 * i + side] = (SDL_Vertex){ { stage->x + side * stage->w, stage->y + bands[i].at * stage->h * 560 / STAGE_H }, colour, { 0, 0 } };
        for (int k = 0; i && k < 6; k++)
            indices[count++] = (int)(2 * i) - 2 + (int[]){ 0, 1, 2, 1, 3, 2 }[k];
    }
    SDL_RenderGeometry(renderer, NULL, vertices, SDL_arraysize(vertices), indices, count);
}

static void draw_oval(float x, float y, float rx, float ry, SDL_FColor colour)
{
    enum { AROUND = 28 };
    SDL_Vertex vertices[AROUND + 1] = { { { x, y }, colour, { 0, 0 } } };
    int indices[3 * AROUND];

    for (int i = 0; i < AROUND; i++) {
        const float a = i * 2 * SDL_PI_F / AROUND;

        vertices[i + 1] = (SDL_Vertex){ { x + rx * cosf(a), y + ry * sinf(a) }, colour, { 0, 0 } };
        indices[3 * i] = 0;
        indices[3 * i + 1] = i + 1;
        indices[3 * i + 2] = (i + 1) % AROUND + 1;
    }
    SDL_RenderGeometry(renderer, NULL, vertices, AROUND + 1, indices, 3 * AROUND);
}

/* The hatchling's eyes are only white in the picture. */
static void draw_eyes(const SceneState *state, const SDL_FRect *stage)
{
    const float scale = stage->w / STAGE_W;

    for (int i = 0; i < 2; i++) {
        const float rx = eyes[i][2] * 0.62f * scale, ry = eyes[i][3] * 0.62f * scale;
        const float x = stage->x + (eyes[i][0] + state->gaze_x * eyes[i][2] * 0.3f) * scale, y = stage->y + (eyes[i][1] + state->gaze_y * eyes[i][3] * 0.24f) * scale;

        draw_oval(x, y, rx, ry, (SDL_FColor){ 0.42f, 0.13f, 0.02f, 1 });
        draw_oval(x, y, rx * 0.86f, ry * 0.86f, (SDL_FColor){ 0.96f, 0.56f, 0.10f, 1 });
        draw_oval(x, y, rx * 0.38f, ry * 0.70f, (SDL_FColor){ 0.03f, 0.01f, 0.03f, 1 });
        draw_oval(x - rx * 0.32f, y - ry * 0.42f, rx * 0.24f, ry * 0.24f, (SDL_FColor){ 1, 1, 1, 1 });
    }
}

static void draw_still(const SceneState *state, const SDL_FRect *stage)
{
    const float awake = SDL_clamp(state->front / SCENE_AWAKE, 0.0f, 1.0f), *high = state->tint.high;

    draw_sky(stage, awake);
    SDL_SetTextureAlphaModFloat(still.withered, 1);
    if (awake < 1)
        SDL_RenderTexture(renderer, still.withered, NULL, stage);
    SDL_SetTextureAlphaModFloat(still.awake, awake);
    SDL_RenderTexture(renderer, still.awake, NULL, stage);
    SDL_SetTextureColorModFloat(still.hole, SDL_min(high[0], 1.0f), SDL_min(high[1], 1.0f), SDL_min(high[2], 1.0f));
    SDL_SetTextureAlphaModFloat(still.hole, state->light);
    SDL_RenderTexture(renderer, still.hole, NULL, stage);
    if (awake > 0.99f)
        draw_eyes(state, stage);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColorFloat(renderer, 0.06f, 0.02f, 0.12f, 0.55f * state->away);
    SDL_RenderFillRect(renderer, stage);
}

bool scene_open(SDL_Renderer *of, SDL_GPUDevice *with)
{
    Reading readings[PLATES] = { 0 };
    bool whole = true;

    renderer = of;
    device = with;
    if (!device)
        return open_still();
    if (!open_shaders()) {
        device = NULL;
        return true;
    }
    for (int i = 0; i < PLATES; i++) {
        readings[i].file = plates[i];
        readings[i].thread = SDL_CreateThread(read_file, "picture", &readings[i]);
        if (!readings[i].thread)
            read_file(&readings[i]);
    }
    for (int i = 0; i < PLATES; i++) {
        SDL_WaitThread(readings[i].thread, NULL);
        textures[i] = readings[i].pixels ? upload(readings[i].pixels, readings[i].w, readings[i].h) : NULL;
        whole &= textures[i] != NULL;
        if (i == PLATE_THINGS)
            things = (Map){ readings[i].pixels, readings[i].w, readings[i].h };
        else if (i == PLATE_FIELDS)
            fields = (Map){ readings[i].pixels, readings[i].w, readings[i].h };
        else
            art_free(readings[i].pixels);
    }
    spot = open_spot();
    return whole && spot && things.w == STAGE_W && things.h == STAGE_H;
}

static void drop_picture(void)
{
    SDL_DestroyTexture(picture);
    if (device) {
        SDL_ReleaseGPUTexture(device, target);
        SDL_ReleaseGPUTexture(device, lit);
    }
    picture = NULL;
    target = lit = NULL;
}

void scene_close(void)
{
    drop_picture();
    SDL_DestroyTexture(spot);
    spot = NULL;
    SDL_DestroyTexture(still.awake);
    SDL_DestroyTexture(still.withered);
    SDL_DestroyTexture(still.hole);
    SDL_zero(still);
    for (int i = 0; i < PLATES && device; i++)
        SDL_ReleaseGPUTexture(device, textures[i]);
    for (int i = 0; i < 2 && device; i++) {
        SDL_ReleaseGPUGraphicsPipeline(device, pipelines[i]);
        SDL_ReleaseGPUSampler(device, samplers[i]);
    }
    memset(textures, 0, sizeof textures);
    memset(pipelines, 0, sizeof pipelines);
    memset(samplers, 0, sizeof samplers);
    art_free(things.pixels);
    art_free(fields.pixels);
    things = fields = (Map){ 0 };
}

bool scene_moves(void)
{
    return device != NULL;
}

/* From the fields at a place of the picture. */
typedef enum { FIELD_WAY, FIELD_WIND, FIELD_NEAR } Field;
static float field_at(float x, float y, Field which)
{
    const int column = SDL_clamp((int)(x * fields.w / STAGE_W), 0, fields.w - 1);
    const int row = SDL_clamp((int)(y * fields.h / STAGE_H), 0, fields.h - 1);

    return fields.pixels ? fields.pixels[4 * (row * fields.w + column) + which] / 255.0f : 0;
}

/* What valley_source does to `at` before the wind, the other way round. The pictures are a little larger than the stage. */
#define LARGER 0.984f

SDL_FPoint scene_shift(const SceneState *state, float x, float y)
{
    const float near = device ? state->sway * (field_at(x, y, FIELD_NEAR) - 0.5f) : 0;
    const float drift_x = 0.30f * sinf(state->time * 0.11f), drift_y = 0.18f * sinf(state->time * 0.083f + 1);

    if (!device)
        return (SDL_FPoint){ 0, 0 };
    return (SDL_FPoint){
        (x - STAGE_W / 2.0f) * (1 / LARGER - 1) - (state->x / STAGE_W - 0.5f + drift_x) * near * 0.016f * STAGE_W,
        (y - STAGE_H / 2.0f) * (1 / LARGER - 1) - (state->y / STAGE_H - 0.5f + drift_y) * near * 0.010f * STAGE_H
    };
}

SceneThing scene_thing_at(const SceneState *state, float x, float y)
{
    const SDL_FPoint shift = scene_shift(state, x, y);
    int number;

    x -= shift.x;
    y -= shift.y;
    if (!things.pixels || x < 0 || y < 0 || x >= STAGE_W || y >= STAGE_H)
        return THING_NONE;
    number = things.pixels[4 * ((int)y * STAGE_W + (int)x)] / 10;
    /* The eyes have numbers of their own. */
    return number >= THING_COUNT ? THING_NEST : (SceneThing)number;
}

static SDL_GPUTexture *new_target(SDL_GPUTextureFormat format, int w, int h, int levels)
{
    return SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo){
        .type = SDL_GPU_TEXTURETYPE_2D, .format = format, .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        .width = (Uint32)w, .height = (Uint32)h, .layer_count_or_depth = 1, .num_levels = (Uint32)levels });
}

static bool fit_picture(int w, int h)
{
    enum { LEVELS = 8 };
    SDL_PropertiesID properties;

    if (picture && w == picture_w && h == picture_h)
        return true;
    drop_picture();
    picture_w = w;
    picture_h = h;
    lit = new_target(SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT, w, h, LEVELS);
    target = new_target(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, w, h, 1);
    if (!lit || !target)
        return false;
    properties = SDL_CreateProperties();
    SDL_SetNumberProperty(properties, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32);
    SDL_SetNumberProperty(properties, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, w);
    SDL_SetNumberProperty(properties, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, h);
    SDL_SetPointerProperty(properties, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, target);
    picture = SDL_CreateTextureWithProperties(renderer, properties);
    SDL_DestroyProperties(properties);
    SDL_SetTextureBlendMode(picture, SDL_BLENDMODE_NONE);
    return picture != NULL;
}

static void draw_pass(SDL_GPUCommandBuffer *commands, int which, SDL_GPUTexture *into, const SDL_GPUTextureSamplerBinding *bindings,
                      int count, const SceneNumbers *numbers)
{
    const SDL_GPUColorTargetInfo output = {
        .texture = into, .load_op = SDL_GPU_LOADOP_DONT_CARE, .store_op = SDL_GPU_STOREOP_STORE, .cycle = true
    };
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &output, 1, NULL);

    SDL_BindGPUGraphicsPipeline(pass, pipelines[which]);
    SDL_BindGPUFragmentSamplers(pass, 0, bindings, (Uint32)count);
    SDL_PushGPUFragmentUniformData(commands, 0, numbers, sizeof *numbers);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}

static void add_up_light(const SceneState *state)
{
    const float *const colours[4] = { state->tint.deep, state->tint.middle, state->tint.high, state->tint.shine };
    SceneNumbers numbers = {
        .light = { state->time, state->light, state->locked, state->heat },
        .pointer = { state->x, state->y, (float)state->thing, state->glow },
        .view = { state->sway, state->dive, state->away, state->front >= SCENE_AWAKE ? 1.0f : 0.0f },
        .look = { state->gaze_x, state->gaze_y, state->lids, state->front }
    };
    SDL_GPUTextureSamplerBinding bindings[PLATES];
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(device);

    if (!commands)
        return;
    for (int i = 0; i < 4; i++)
        memcpy(numbers.tints[i], colours[i], 3 * sizeof(float));
    memcpy(numbers.gate, gate, sizeof numbers.gate);
    memcpy(numbers.box, box, sizeof numbers.box);
    memcpy(numbers.eyes, eyes, sizeof numbers.eyes);
    for (int i = 0; i < PLATES; i++)
        bindings[i] = (SDL_GPUTextureSamplerBinding){ textures[i], samplers[i == PLATE_THINGS] };
    draw_pass(commands, 0, lit, bindings, PLATES, &numbers);
    /* The smaller levels are the glow around what is bright, and the valley out of focus. */
    SDL_GenerateMipmapsForGPUTexture(commands, lit);
    draw_pass(commands, 1, target, &(SDL_GPUTextureSamplerBinding){ lit, samplers[0] }, 1, &numbers);
    SDL_SubmitGPUCommandBuffer(commands);
}

/* What flies about: sparks where the life comes back, embers over the withered land, pollen, splinters. */
typedef enum { FREE, SPARK, EMBER, POLLEN, SPLINTER } Kind;
static struct {
    Kind kind;
    float x, y, vx, vy, age, life, size, turn, spin;
    SDL_FColor colour;
} motes[520];

static float chance(float low, float high)
{
    return low + (high - low) * SDL_randf();
}

static void fly(Kind kind, float x, float y, float vx, float vy, float life, float size, SDL_FColor colour)
{
    for (size_t i = 0; i < SDL_arraysize(motes); i++)
        if (motes[i].kind == FREE) {
            motes[i].kind = kind;
            motes[i].x = x;
            motes[i].y = y;
            motes[i].vx = vx;
            motes[i].vy = vy;
            motes[i].age = 0;
            motes[i].life = life;
            motes[i].size = size;
            motes[i].turn = chance(0, 6.3f);
            motes[i].spin = chance(-7, 7);
            motes[i].colour = colour;
            return;
        }
}

void scene_burst(void)
{
    for (int i = 0; i < 90; i++) {
        const float a = chance(0, 6.283f), out = SDL_randf(), speed = chance(180, 980);
        const float x = gate[0] + cosf(a) * gate[2] * out, y = gate[1] + sinf(a) * gate[3] * out;
        const float bright = chance(0, 1);

        fly(SPLINTER, x, y, cosf(a) * speed, sinf(a) * speed * 0.8f - 320, chance(0.9f, 1.9f), chance(12, 46),
            (SDL_FColor){ 0.16f + 0.60f * bright, 0.03f + 0.18f * bright, 0.26f + 0.62f * bright, 1 });
        fly(SPARK, x, y, cosf(a) * speed * 0.7f, sinf(a) * speed * 0.7f - 60, chance(0.6f, 1.6f), chance(5, 16),
            (SDL_FColor){ 1, 0.55f + 0.3f * bright, 0.95f, 1 });
    }
}

/* `per_second` of something, on the average. */
static bool now_and_then(float per_second, float step)
{
    return SDL_randf() < per_second * step;
}

static void let_fly(const SceneState *state, float step)
{
    const bool moves = state->front > 0 && state->front < SCENE_AWAKE - 1;

    for (int i = 0; moves && i < 110; i++) {
        const float x = chance(0, STAGE_W), y = chance(0, STAGE_H), away = field_at(x, y, FIELD_WAY) * 32 - state->front;

        if (away > -1.8f && away < 1.0f && now_and_then(26, step)) {
            const bool gold = SDL_randf() < 0.75f;

            fly(SPARK, x, y, chance(-26, 26), chance(-120, -26), chance(0.6f, 1.7f), chance(3, 11) * (0.5f + field_at(x, y, FIELD_NEAR)),
                gold ? (SDL_FColor){ 1, 0.84f, 0.42f, 1 } : (SDL_FColor){ 0.95f, 0.55f, 1, 1 });
        }
    }
    if (state->locked > 0.5f && now_and_then(16 * state->heat, step))
        fly(EMBER, gate[0] + chance(-1.7f, 1.7f) * gate[2], gate[1] + chance(0.2f, 1.25f) * gate[3], chance(-14, 14), chance(-70, -22),
            chance(1.6f, 3.6f), chance(3, 7), (SDL_FColor){ 1, 0.30f, 0.90f, 1 });
    if (state->front > 12 && now_and_then(5, step)) {
        const float x = chance(0, STAGE_W), y = chance(480, 1040);

        if (field_at(x, y, FIELD_WAY) * 32 < state->front)
            fly(POLLEN, x, y, chance(-16, 22), chance(-20, 4), chance(5, 10), chance(3, 6), (SDL_FColor){ 1, 0.95f, 0.62f, 1 });
    }
}

static void draw_motes(const SceneState *state, const SDL_FRect *stage, float step)
{
    const float scale = stage->w / STAGE_W, shown = 1 - 0.75f * state->away;

    let_fly(state, step);
    for (size_t i = 0; i < SDL_arraysize(motes); i++) {
        const float left = 1 - motes[i].age / motes[i].life, x = stage->x + motes[i].x * scale, y = stage->y + motes[i].y * scale;
        float size = motes[i].size * scale, light;

        if (motes[i].kind == FREE)
            continue;
        motes[i].age += step;
        motes[i].x += motes[i].vx * step;
        motes[i].y += motes[i].vy * step;
        motes[i].turn += motes[i].spin * step;
        if (motes[i].age >= motes[i].life) {
            motes[i].kind = FREE;
            continue;
        }
        if (motes[i].kind == SPLINTER) {
            const float narrow = 0.35f + 0.65f * fabsf(cosf(motes[i].turn * 1.7f)), c = cosf(motes[i].turn), s = sinf(motes[i].turn);
            const float corners[4][2] = { { 0, -1.5f }, { 0.62f * narrow, -0.1f }, { 0.1f, 1.2f }, { -0.55f * narrow, 0.15f } };
            SDL_Vertex vertices[4];

            motes[i].vy += 1500 * step;
            for (int k = 0; k < 4; k++) {
                const float tone = (k & 1 ? 1.35f : 0.65f), away = SDL_min(1.0f, left * 3) * shown;

                vertices[k] = (SDL_Vertex){ { x + (corners[k][0] * c - corners[k][1] * s) * size, y + (corners[k][0] * s + corners[k][1] * c) * size },
                                            { motes[i].colour.r * tone, motes[i].colour.g * tone, motes[i].colour.b * tone, away }, { 0, 0 } };
            }
            SDL_RenderGeometry(renderer, NULL, vertices, 4, (const int[]){ 0, 1, 2, 0, 2, 3 }, 6);
            continue;
        }
        light = motes[i].kind == POLLEN ? sinf(SDL_PI_F * left) * (0.35f + 0.25f * sinf(motes[i].turn * 2))
              : motes[i].kind == EMBER ? sinf(SDL_PI_F * left) * 0.8f : left * (0.75f + 0.45f * sinf(motes[i].turn * 5));
        motes[i].vx += (motes[i].kind == SPARK ? -motes[i].vx * 1.6f : 18 * sinf(motes[i].age * 1.7f + motes[i].turn)) * step;
        motes[i].vy += motes[i].kind == SPARK ? (-46 - motes[i].vy) * 1.6f * step : 0;
        size *= 2;
        SDL_SetTextureColorModFloat(spot, motes[i].colour.r, motes[i].colour.g, motes[i].colour.b);
        SDL_SetTextureAlphaModFloat(spot, SDL_clamp(light * shown, 0.0f, 1.0f));
        SDL_RenderTexture(renderer, spot, NULL, &(SDL_FRect){ x - size, y - size, 2 * size, 2 * size });
    }
}

/* Three butterflies on ways of their own, where the land is awake. */
static void draw_butterflies(const SceneState *state, const SDL_FRect *stage)
{
    static const struct { float x, y, wide, high, pace, size; SDL_FColor colour; } flights[] = {
        { 1010, 900, 200, 62, 0.27f, 15, { 1, 0.62f, 0.16f, 1 } }, { 640, 790, 230, 80, 0.21f, 13, { 0.45f, 0.78f, 1, 1 } },
        { 1700, 610, 130, 80, 0.24f, 11, { 1, 0.52f, 0.86f, 1 } }
    };
    const float scale = stage->w / STAGE_W;

    for (size_t i = 0; i < SDL_arraysize(flights); i++) {
        const float t = state->time * flights[i].pace + 2.1f * i, x = flights[i].x + flights[i].wide * sinf(t * 1.3f) + 30 * sinf(t * 7.1f);
        const float y = flights[i].y + flights[i].high * sinf(t * 2.1f + i) + 16 * sinf(t * 9.7f);
        const float ahead = cosf(t * 1.3f) >= 0 ? 1.0f : -1.0f, beat = 0.25f + 0.75f * fabsf(sinf(state->time * (13 + 1.7f * i)));
        const float size = flights[i].size * scale, shown = (1 - state->away) * SDL_clamp((state->front - field_at(x, y, FIELD_WAY) * 32) / 2, 0.0f, 1.0f);

        for (int wing = 0; wing < 4 && shown > 0; wing++) {
            const float side = wing & 1 ? 1.0f : -1.0f, low = wing & 2 ? 1.0f : 0.0f, reach = (low ? 0.72f : 1.0f) * beat * size;
            const SDL_FColor c = { flights[i].colour.r, flights[i].colour.g, flights[i].colour.b, shown };
            const SDL_FColor dark = { c.r * 0.35f, c.g * 0.22f, c.b * 0.35f, shown };
            const float cx = stage->x + x * scale, cy = stage->y + y * scale;
            const SDL_Vertex vertices[4] = {
                { { cx, cy }, dark, { 0, 0 } }, { { cx + side * reach + ahead * 0.2f * size, cy + (low ? 0.15f : -0.95f) * size }, dark, { 0, 0 } },
                { { cx + side * reach * 1.12f, cy + (low ? 0.65f : -0.35f) * size }, c, { 0, 0 } }, { { cx + side * reach * 0.42f, cy + (low ? 0.80f : 0.22f) * size }, c, { 0, 0 } }
            };

            SDL_RenderGeometry(renderer, NULL, vertices, 4, (const int[]){ 0, 1, 2, 0, 2, 3 }, 6);
        }
    }
}

void scene_draw(const SceneState *state, const SDL_FRect *stage, float step)
{
    if (!device && still.awake)
        draw_still(state, stage);
    if (!device || !fit_picture((int)stage->w, (int)stage->h))
        return;
    add_up_light(state);
    SDL_RenderTexture(renderer, picture, NULL, stage);
    if (state->dive <= 0) {
        draw_butterflies(state, stage);
        draw_motes(state, stage, step);
    }
}
