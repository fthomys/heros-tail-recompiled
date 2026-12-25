#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "recomp_types.h"

/* Direct3D calls this with its device right after it made the GPU semaphore. */
static void device_made(void)
{
    d3d_semaphore_created(g_ecx);
}

static const DiscHook hooks[] = {
    HOOK_ENTER(0x00283020, device_made),
};

const Disc disc_usa = {
    "usa", USA_TITLE, USA_XBE_SHA256, USA_ALSO_SHA256, USA_REFRESH,
    hooks, sizeof hooks / sizeof *hooks
};
