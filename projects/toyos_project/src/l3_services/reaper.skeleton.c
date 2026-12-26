#include "reaper.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ReaperResult reaper_init(void)
{
    /* TODO(REAPER): reaper_init — Boot; initialize cleanup execution context before user processes. */
    return REAPER_NOT_IMPLEMENTED;
}

ReaperResult reaper_run_one(void)
{
    /* TODO(REAPER): reaper_run_one — Normal context, claim terminated inactive PCB; restore console, cleanup FD/IPC, unmap/free resources, then publish exit record and reclaim PCB. */
    return REAPER_NOT_IMPLEMENTED;
}

