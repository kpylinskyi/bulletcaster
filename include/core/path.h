#ifndef BULLETCASTER_PATH_H
#define BULLETCASTER_PATH_H

#include <stdbool.h>
#include <stddef.h>

#define PATH_MAX_LENGTH 1024

// turns a path relative to the executable's folder (e.g. "assets/...", "shaders/...")
// into a full one, so the game finds its files whatever the working directory is;
// false if it does not fit in out_size
bool path_resolve(char *out, size_t out_size, const char *relative);

#endif //BULLETCASTER_PATH_H
