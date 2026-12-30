#ifndef HEROS_TAIL_GAME_LIBRARY_H
#define HEROS_TAIL_GAME_LIBRARY_H

#include <stddef.h>
#include <stdint.h>

/* Raise the number when anything here changes, or when players have to translate their disc
 * again for a fix in recomp/, a seed or a patch: their library outlives updates of the program. */
#define GAME_LIBRARY_INTERFACE 10u

typedef void (*GuestFunction)(void);

/* For what the game does by a fixed amount in every frame. It was made for 60 a second; at the disc's own rate, 50 too, a
 * frame counts as one. */
typedef struct FrameShare {
    volatile float length;          /* of this frame in sixtieths of a second */
    volatile uint32_t count;        /* 1 in a frame with which another sixtieth begins, else 0 */
    float (*part)(float part);      /* what is a part of the way in a sixtieth, in this frame */
    void (*watch)(uint32_t at, uint32_t who, float before, float change);
    float (*late)(uint32_t at, float value);    /* of what the instruction there got, that of a sixtieth ago */
} FrameShare;

typedef struct GameHost {
    uint32_t interface_number, registers_size;

    ptrdiff_t memory_offset;
    uint32_t code_low, code_high;
    /* Where Windows keeps g_recomp_regs: in which block of a thread, and where in it. */
    uint32_t tls_index, tls_offset;
    volatile uint32_t *calls, *calls_next;
    volatile uint64_t *calls_count;

    GuestFunction (*lookup_import)(uint32_t va);
    GuestFunction (*lookup_kernel)(uint32_t va);
    void (*call_failed)(uint32_t va);
    void (*call_not_code)(uint32_t va);
    void (*untranslated)(const char *text, uint32_t va);
    void (*unresolved)(uint32_t va);
    void (*debug_service)(uint32_t service, uint32_t argument);
    void (*cpuid)(uint32_t leaf, uint32_t subleaf, uint32_t out[4]);
    uint64_t (*time_stamp)(void);
    uint32_t (*port_in)(uint32_t port, int width);
    void (*port_out)(uint32_t port, uint32_t value, int width);
    void *(*jump_slot)(uint32_t va);
    int (*jump_back)(uint32_t va, uint32_t value);
    void *set_jump;
    const FrameShare *frame;

    void *(*calloc)(size_t count, size_t size);
    void *(*memcpy)(void *to, const void *from, size_t size);
    void *(*memmove)(void *to, const void *from, size_t size);
    void *(*memset)(void *to, int value, size_t size);
    int (*memcmp)(const void *a, const void *b, size_t size);
    double (*sin)(double), (*cos)(double), (*tan)(double), (*atan2)(double, double);
    double (*log2)(double), (*log1p)(double), (*exp2)(double), (*expm1)(double);
    double (*floor)(double), (*ceil)(double), (*trunc)(double), (*rint)(double), (*nearbyint)(double);
    double (*fmod)(double, double), (*remquo)(double, double, int *);
    double (*frexp)(double, int *), (*ldexp)(double, int), (*scalbn)(double, int);
} GameHost;

/* Where the program can step in. `function` starts as the game's own code, or as nothing for
 * a hook that only runs before it. A row with address 0 ends the table. */
typedef struct GameLibraryHook {
    uint32_t address, replaces;
    GuestFunction *function;
    GuestFunction original;
} GameLibraryHook;

typedef struct GameLibrary {
    uint32_t interface_number, registers_size;
    const char *xbe_sha256;
    GuestFunction (*lookup)(uint32_t va);
    GuestFunction entry;
    const GameLibraryHook *hooks;
} GameLibrary;

/* The library's only export. NULL when the two do not fit together. */
#define GAME_LIBRARY_OPEN "game_library_open"
typedef const GameLibrary *(*GameLibraryOpen)(const GameHost *host);

#endif
