#ifndef HEROS_TAIL_LAUNCHER_ART_H
#define HEROS_TAIL_LAUNCHER_ART_H

#include <stddef.h>

#include "art_files.h"

/* The pictures in assets/launcher/ and the launcher's fonts, built into the program: ART_MOON_JPG and so on. */
#define ART_NAME(name, number, path) ART_##name = number,
typedef enum { ART_FILES(ART_NAME) ART_COUNT } ArtFile;
#undef ART_NAME

const unsigned char *art_file(ArtFile file, size_t *size);
/* The pixels of a picture with so many channels, for art_free(). NULL when it cannot be read, which the log says. */
unsigned char *art_read(ArtFile file, int channels, int *w, int *h);
void art_free(unsigned char *pixels);

#endif
