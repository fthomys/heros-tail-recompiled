/* A file opened for the game alone cannot be opened while a second copy or a virus scanner
 * reads it. The game gets nothing then. */

#include "imports.h"

enum { ARG_SHARE_ACCESS = 6, SHARE_READ = 1 };

void on_nt_create_file(void)
{
    ARGUMENT(ARG_SHARE_ACCESS) |= SHARE_READ;
    recomp_lookup_kernel(IMPORT_NT_CREATE_FILE)();
}
