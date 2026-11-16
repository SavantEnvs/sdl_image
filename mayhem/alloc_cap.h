#ifndef MAYHEM_ALLOC_CAP_H
#define MAYHEM_ALLOC_CAP_H
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdlib.h>

/* Allocation cap, installed once from LLVMFuzzerInitialize (no per-input state). A memory-limited application
   gets NULL for a request this large rather than aborting, and SDL_image's loaders already handle NULL, so
   oversized sizes from untrusted headers are reported as ordinary load failures instead of OOM defects. */
#define MAYHEM_ALLOC_CAP ((size_t)256 << 20)

static void *mayhem_malloc(size_t n) { return n > MAYHEM_ALLOC_CAP ? NULL : malloc(n); }
static void *mayhem_calloc(size_t n, size_t m)
{
    if (m != 0 && n > MAYHEM_ALLOC_CAP / m) {
        return NULL;
    }
    return calloc(n, m);
}
static void *mayhem_realloc(void *p, size_t n) { return n > MAYHEM_ALLOC_CAP ? NULL : realloc(p, n); }

/* SDL's default assertion handler prompts and then exits with code 42 (SDL_AbortAssertion), which libFuzzer
   reports as an uncategorized "fuzz target exited". Abort instead so a failed SDL_assert / STBI_ASSERT is a
   real crash. Installed once, like the cap; it keeps no state. */
static SDL_AssertState SDLCALL mayhem_assert_abort(const SDL_AssertData *data, void *userdata)
{
    (void)userdata;
    SDL_Log("SDL assertion failed: '%s' at %s:%d (%s)", data->condition, data->filename, data->linenum,
            data->function);
    abort();
    return SDL_ASSERTION_ABORT;
}

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc;
    (void)argv;
    SDL_SetMemoryFunctions(mayhem_malloc, mayhem_calloc, mayhem_realloc, free);
    SDL_SetAssertionHandler(mayhem_assert_abort, NULL);
    return 0;
}
#endif
