#include "engine.h"

#include <stdio.h>
#include <string.h>

#include "recomp_types.h"

enum { CLASS_NAME = 0x4, MOV_EAX = 0xB8 };

void engine_name(uint32_t object, char *name, int size)
{
    const uint32_t table = object ? MEM32(object) : 0, function = table ? MEM32(table) : 0;
    const uint32_t record = function && MEM8(function) == MOV_EAX ? MEM32(function + 1) : 0;
    const uint32_t text = record ? MEM32(record + CLASS_NAME) : 0;
    int length = 0;

    for (; text && length < size - 1 && MEM8(text + (uint32_t)length); length++)
        name[length] = (char)MEM8(text + (uint32_t)length);
    name[length] = 0;
}

bool engine_is(uint32_t object, const char *name)
{
    char found[64];

    engine_name(object, found, sizeof found);
    return !strcmp(found, name);
}

uint32_t engine_call(uint32_t address, uint32_t object, int count, const uint32_t *arguments)
{
    const RecompRegs before = g_recomp_regs;
    const recomp_func_t function = recomp_lookup(address);
    uint32_t result;

    if (!function) {
        fprintf(stderr, "[ENGINE] no function at %08X\n", address);
        return 0;
    }
    g_ecx = object;
    for (int i = count; i-- > 0;) {
        g_esp -= 4;
        MEM32(g_esp) = arguments[i];
    }
    /* The return address, which nobody uses. */
    g_esp -= 4;
    MEM32(g_esp) = 0;
    function();
    result = g_eax;
    g_recomp_regs = before;
    return result;
}

uint32_t engine_call_own(uint32_t place, uint32_t object, int count, const uint32_t *arguments)
{
    return engine_call(MEM32(MEM32(object) + place), object, count, arguments);
}
