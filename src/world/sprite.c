//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "world/sprite.h"

#include <stddef.h>

#define SPRITE_PATH_ENTRY(name, file) [name] = "assets/LAB/sprites/" file ".png",

static const char *const sprite_paths[SPRITE_COUNT] = {
    SPRITE_LIST(SPRITE_PATH_ENTRY)
};

#undef SPRITE_PATH_ENTRY

const char *sprite_asset_path(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        return NULL;
    }

    return sprite_paths[id];
}
