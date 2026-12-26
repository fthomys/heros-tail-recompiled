#include "art.h"

#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

#include "../log.h"

#ifdef _WIN32

#include <windows.h>

const unsigned char *art_file(ArtFile file, size_t *size)
{
    const HRSRC found = FindResourceW(NULL, MAKEINTRESOURCEW(file), MAKEINTRESOURCEW(10));     /* RT_RCDATA */
    const HGLOBAL loaded = found ? LoadResource(NULL, found) : NULL;

    *size = loaded ? SizeofResource(NULL, found) : 0;
    return loaded ? LockResource(loaded) : NULL;
}

#else

#ifdef __APPLE__
#define SECTION ".section __TEXT,__const\n"
#define SYMBOL(name) "_" name
#else
#define SECTION ".section .rodata\n"
#define SYMBOL(name) name
#endif

#define TAKE_IN(name, number, path) \
    __asm__(SECTION ".balign 16\n" SYMBOL("art_" #name) ":\n.incbin \"" path "\"\n" \
            SYMBOL("art_end_" #name) ":\n.byte 0\n.text\n"); \
    extern const unsigned char art_##name[] __attribute__((visibility("hidden"))), \
        art_end_##name[] __attribute__((visibility("hidden")));
ART_FILES(TAKE_IN)

const unsigned char *art_file(ArtFile file, size_t *size)
{
    switch (file) {
#define CASE(name, number, path) \
    case ART_##name: \
        *size = (size_t)(art_end_##name - art_##name); \
        return art_##name;
    ART_FILES(CASE)
    default:
        *size = 0;
        return NULL;
    }
}

#endif

unsigned char *art_read(ArtFile file, int channels, int *w, int *h)
{
    size_t size;
    const unsigned char *data = art_file(file, &size);
    unsigned char *pixels = data ? stbi_load_from_memory(data, (int)size, w, h, &(int){ 0 }, channels) : NULL;

    if (!pixels)
        log_line(LOG_ERROR, "launcher", "picture %d cannot be read", (int)file);
    return pixels;
}

void art_free(unsigned char *pixels)
{
    stbi_image_free(pixels);
}
