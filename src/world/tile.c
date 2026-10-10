#include "world/tile.h"

#include <stddef.h>

#define TILE_PATH_ENTRY(name, file) [name] = "assets/LAB/wall/" file ".png",

static const char *const tile_paths[TILE_COUNT] = {
    TILE_LIST(TILE_PATH_ENTRY)
};

#undef TILE_PATH_ENTRY

const char *tile_asset_path(const TileTextureId id) {
    if ((int) id <= TILE_NONE || (int) id >= TILE_COUNT) {
        return NULL;
    }

    return tile_paths[id];
}
