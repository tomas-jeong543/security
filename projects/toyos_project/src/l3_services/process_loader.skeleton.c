#include "process_loader.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

LoaderResult loader_prepare(ProcessId caller, const char *path, ByteCount path_length, const char *const *argv, EntryCount argc, LoaderTarget *target, LoaderImage *out)
{
    (void)caller;
    (void)path;
    (void)path_length;
    (void)argv;
    (void)argc;
    (void)target;
    (void)out;
    /* TODO(LOADER): loader_prepare — Kernel snapshots only; validate header/ranges, argc<=16, prepare BSS/stack/heap; rollback partial mappings before returning failure. */
    return LOADER_NOT_IMPLEMENTED;
}

LoaderResult loader_discard(LoaderTarget *target)
{
    (void)target;
    /* TODO(LOADER): loader_discard — Spawn rollback or reaper only; target inactive; retire prepared mappings, no PCB mutation. */
    return LOADER_NOT_IMPLEMENTED;
}

