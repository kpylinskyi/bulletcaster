#include "core/path.h"

#include <SDL3/SDL.h>

bool path_resolve(char *out, const size_t out_size, const char *relative) {
    // cached by SDL, ends with a path separator
    const char *base = SDL_GetBasePath();
    if (!base) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
            "Failed to get executable folder, loading from the working directory: %s", SDL_GetError());
        base = "";
    }

    const int length = SDL_snprintf(out, out_size, "%s%s", base, relative);
    if (length < 0 || (size_t) length >= out_size) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Path too long: %s%s", base, relative);
        return false;
    }

    return true;
}
