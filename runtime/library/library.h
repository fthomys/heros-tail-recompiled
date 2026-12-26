/* Comes before every file of translated code in a game library. The library uses no C
 * library and no headers of the system, so a player needs nothing but the compiler. */
#ifndef HEROS_TAIL_LIBRARY_H
#define HEROS_TAIL_LIBRARY_H

#define RECOMP_GENERATED_CODE
#define RECOMP_REGS_BLOCK

#include <stddef.h>
#include <stdint.h>

#define LOCAL __attribute__((visibility("hidden")))

#ifdef _WIN32
/* Constant for the compiler, so that it looks the block up once per function. */
extern const uint32_t library_tls_index LOCAL, library_tls_offset LOCAL;
struct RecompRegs;

/* A library cannot name a thread-local variable of the program on Windows. */
static inline __attribute__((always_inline)) struct RecompRegs *library_registers(void)
{
    char *block;

    __asm__("movq %%gs:0x58, %0\n\tmovq (%0,%1,8), %0"
            : "=&r"(block) : "r"((uint64_t)library_tls_index));
    return (struct RecompRegs *)(block + library_tls_offset);
}
#define RECOMP_REGS library_registers()
#endif

#include "recomp_types.h"

extern const ptrdiff_t library_memory_offset LOCAL;
extern const uint32_t library_code_low LOCAL, library_code_high LOCAL;
extern volatile uint32_t *const library_calls LOCAL, *const library_calls_next LOCAL;
extern volatile uint64_t *const library_calls_count LOCAL;

/* As in game_library.h. */
typedef struct FrameShare {
    volatile float length;
    volatile uint32_t count;
    float (*part)(float part);
    void (*watch)(uint32_t at, uint32_t who, float before, float change);
} FrameShare;
extern const FrameShare *const library_frame LOCAL;

/* The instructions in config/<version>.frames.json: a step that is added, a part of the way that is gone, a divisor that
 * makes one, what is left of a value that gets smaller, a counter. */
#define FRAME_STEP(value) ((value) * library_frame->length)
#define FRAME_PART(value) (library_frame->length == 1.0f ? (value) : library_frame->part(value))
#define FRAME_DIVISOR(value) (library_frame->length == 1.0f ? (value) : 1.0f / library_frame->part(1.0f / (value)))
#define FRAME_DECAY(value) (library_frame->length == 1.0f ? (value) : 1.0f - library_frame->part(1.0f - (value)))
#define FRAME_COUNT library_frame->count
#define FRAME_WATCH(at, before, change) library_frame->watch(at, esi ^ edi << 1 ^ ebx << 2 ^ esp << 4, before, change)
#define FRAME_FLOAT(bits) ((union { uint32_t u; float f; }){ .u = (bits) }).f
#define FRAME_BITS(value) ((union { float f; uint32_t u; }){ .f = (value) }).u

#define g_xbox_mem_offset library_memory_offset
#define g_xbox_code_lo library_code_low
#define g_xbox_code_hi library_code_high
#define g_icall_trace library_calls
#define g_icall_trace_idx (*library_calls_next)
#define g_icall_count (*library_calls_count)

#endif
