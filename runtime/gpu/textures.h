#ifndef HT_GPU_TEXTURES_H
#define HT_GPU_TEXTURES_H

#include <SDL3/SDL_gpu.h>

/* One texture stage as the game set it up. */
typedef struct {
    uint32_t address;           /* guest address of the first texel */
    uint32_t format;            /* the colour code, TEXTURE_FORMAT_* */
    uint32_t width, height, levels;
    uint32_t depth;             /* layers of a 3D texture; 0 and 1 are a flat one */
    uint32_t pitch;             /* bytes per row, linear formats only */
    uint32_t palette, palette_colors;
    int cube;
} Texture;

enum {
    TEXTURE_FORMAT_X1R5G5B5 = 0x03, TEXTURE_FORMAT_A4R4G4B4 = 0x04, TEXTURE_FORMAT_R5G6B5 = 0x05,
    TEXTURE_FORMAT_A8R8G8B8 = 0x06,
    TEXTURE_FORMAT_P8 = 0x0B,
    TEXTURE_FORMAT_DXT1 = 0x0C, TEXTURE_FORMAT_DXT3 = 0x0E, TEXTURE_FORMAT_DXT5 = 0x0F,
    TEXTURE_FORMAT_LIN_R5G6B5 = 0x11, TEXTURE_FORMAT_LIN_A8R8G8B8 = 0x12, TEXTURE_FORMAT_LIN_X1R5G5B5 = 0x1C
};

void textures_start(SDL_GPUDevice *device);
/* 1 filters as the game asks for it. */
void textures_set_anisotropy(uint32_t most);
void texture_read(Texture *texture, const uint32_t *reg, int stage);
/* Linear formats take coordinates in texels, all others from 0 to 1. */
int texture_is_linear(uint32_t format);
/* Formats without alpha read it as 1. */
int texture_is_opaque(uint32_t format);
uint32_t texture_texel_bytes(uint32_t format);

/* The first level of a picture that is not made of blocks, as 0xAARRGGBB. */
void texture_decode(const Texture *texture, const uint8_t *data, uint32_t *out);
/* The same for any flat texture, its palette apart. Any thread. */
void texture_decode_first(const Texture *texture, const uint8_t *data, const uint32_t *palette,
                          uint32_t *out);
/* The picture on the card, uploaded again when the game changed it, or what a pack has in its place. */
SDL_GPUTexture *texture_picture(const Texture *texture, int *from_pack);
/* A picture of ours, `side` pixels wide and high as 0xAARRGGBB, in place of the texture at an address. Without pixels
 * the game's own are shown again, and with address 0 everywhere. On any thread. */
void textures_show(uint32_t address, uint32_t side, const uint32_t *pixels);
/* Filter and edges of a stage. A pack's picture is larger than the game's and has all smaller levels. */
SDL_GPUSampler *texture_sampler(const uint32_t *reg, int stage, int from_pack);
/* Call once a frame: lets go of what was not used for a while. */
void textures_next_frame(void);

#endif
