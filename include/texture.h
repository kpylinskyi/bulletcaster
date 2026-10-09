//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#ifndef BULLETCASTER_TEXTURE_H
#define BULLETCASTER_TEXTURE_H

#include <stdbool.h>
#include <stdint.h>

#define TILE_TEXTURE_WIDTH  64
#define TILE_TEXTURE_HEIGHT 64

// macro to store tile name and it's corresponding texture name (without file extension)
#define TILE_LIST(X) \
    X(TILE_ROCK_DARK,               "tile000") /* dark cracked rock */ \
    X(TILE_DOOR_EXIT,               "tile050") /* grey door frame, red EXIT sign */ \
    X(TILE_DOOR_SHUTTER,            "tile051") /* grey door, dark slats */ \
    X(TILE_BLUE_BRICK_CRACKED,      "tile065") /* rough, cracked blue brick */ \
    X(TILE_BLUE_BRICK_LIGHT,        "tile066") /* bright blue brick */ \
    X(TILE_BLUE_BRICK_SHADED,       "tile067") /* blue brick, shaded */ \
    X(TILE_BLUE_BRICK_PLAIN,        "tile068") /* plain blue brick */ \
    X(TILE_BLUE_BRICK_MUTED,        "tile069") /* muted blue brick */ \
    X(TILE_BLUE_BRICK_DEEP,         "tile070") /* deep, dark blue brick */ \
    X(TILE_BLUE_BARS,               "tile071") /* grey bars on blue brick */ \
    X(TILE_BLUE_BRICK_GRATE,        "tile072") /* blue brick, grate at the bottom */ \
    X(TILE_BLUE_BRICK_VENT,         "tile073") /* blue brick, small vent */ \
    X(TILE_BLUE_PIPE,               "tile074") /* grey pipe on blue brick */ \
    X(TILE_BLUE_HOLE,               "tile075") /* cracked wall with a black hole */ \
    X(TILE_BLUE_COIL_SINGLE,        "tile076") /* one glowing coil column */ \
    X(TILE_BLUE_COIL_DOUBLE,        "tile077") /* two glowing coil columns */ \
    X(TILE_BLUE_COIL_BAND,          "tile078") /* horizontal glowing coil band */ \
    X(TILE_BLUE_BRICK_BAND,         "tile079") /* blue brick, grey band */ \
    X(TILE_BLUE_PANELS_TALL,        "tile080") /* tall blue panels */ \
    X(TILE_BLUE_PANELS_TALL_DARK,   "tile081") /* tall blue panels, dark */ \
    X(TILE_BLUE_HAZARD,             "tile082") /* orange/black hazard stripes */ \
    X(TILE_BLUE_DIAMOND,            "tile083") /* flat blue diamond */ \
    X(TILE_BLUE_BEVEL_QUAD,         "tile084") /* four beveled blue blocks */ \
    X(TILE_BLUE_GRID_DARK,          "tile085") /* dark blue grid panels */ \
    X(TILE_BLUE_GRID,               "tile086") /* blue grid panels */ \
    X(TILE_BLUE_COIL_SINGLE_DARK,   "tile087") /* coil column, dark background */ \
    X(TILE_BLUE_COIL_BAND_DARK,     "tile088") /* coil band, dark background */ \
    X(TILE_RUST_ROCK_LIGHT,         "tile089") /* light rust rock */ \
    X(TILE_RUST_ROCK_CRACKED,       "tile090") /* rust rock, dark crack */ \
    X(TILE_RUST_ROCK_VEINED,        "tile091") /* dark rust rock, veins */ \
    X(TILE_RUST_SPECKLED,           "tile092") /* dark speckled rust */ \
    X(TILE_GREY_STRIPES,            "tile093") /* grey horizontal stripes */ \
    X(TILE_GREY_PIPE_PANEL,         "tile094") /* grey panel, vertical pipe */ \
    X(TILE_GREY_LADDER_FRAME,       "tile095") /* grey rail / ladder frame */ \
    X(TILE_GREY_STRIPES_DARK,       "tile096") /* darker horizontal stripes */ \
    X(TILE_GREY_QUAD_DARK,          "tile097") /* dark grey, four panels */ \
    X(TILE_GREY_GRID,               "tile098") /* dark grey 3x3 grid */ \
    X(TILE_GREY_CONCRETE,           "tile099") /* flat grey concrete */ \
    X(TILE_GREY_SPLIT_VERTICAL,     "tile100") /* two vertical panels */ \
    X(TILE_GREY_RIVET_SPLIT_LIGHT,  "tile101") /* two riveted panels, light */ \
    X(TILE_GREY_RIVET_SPLIT_SHADED, "tile102") /* two riveted panels, one shaded */ \
    X(TILE_GREY_SPLIT_HORIZONTAL,   "tile103") /* two horizontal panels */ \
    X(TILE_GREY_RIVET_PLATES,       "tile104") /* riveted horizontal plates */ \
    X(TILE_WOOD_PLANKS,             "tile105") /* red-brown wood planks */ \
    X(TILE_RED_BRICK,               "tile106") /* red brick */ \
    X(TILE_GRIME_GRADIENT,          "tile107") /* dirty black-to-grey gradient */ \
    X(TILE_RUST_CHEVRON,            "tile108") /* grey V brace on rust */ \
    X(TILE_GREY_CHEVRON,            "tile109") /* grey V brace on dark grey */ \
    X(TILE_BLACK_BRICK,             "tile110") /* black brick */ \
    X(TILE_GREY_BEVEL_QUAD,         "tile111") /* four beveled grey blocks */ \
    X(TILE_GREY_QUAD,               "tile112") /* grey, four panels */ \
    X(TILE_GREY_DIAMOND,            "tile113") /* grey diamond */ \
    X(TILE_ROCK_SPECKLED,           "tile115") /* dark speckled stone */ \
    X(TILE_GREY_PLATE,              "tile116") /* single riveted plate */ \
    X(TILE_GREY_PLATE_QUAD,         "tile117") /* four riveted plates */ \
    X(TILE_BLACK_BRICK_ROUGH,       "tile118") /* rough black brick */ \
    X(TILE_GREEN_PLATE,             "tile119") /* green riveted plate */ \
    X(TILE_GREEN_VENT,              "tile120") /* green plate, vent lines */ \
    X(TILE_GREEN_QUAD,              "tile121") /* light green, four panels */ \
    X(TILE_GREEN_SPLIT,             "tile122") /* green, vertical split, rivets */ \
    X(TILE_GREEN_PLAIN,             "tile123") /* plain dark green */ \
    X(TILE_GREEN_CAMO,              "tile124") /* green camo / foliage */ \
    X(TILE_GREEN_HAZARD,            "tile125") /* green with hazard stripe */ \
    X(TILE_RUST_SWIRL,              "tile126") /* swirling rust */ \
    X(TILE_BLUE_SWIRL,              "tile127") /* swirling blue */ \
    X(TILE_GREEN_KEYPAD,            "tile128") /* green panel, white keypad */ \
    X(TILE_GREEN_RUST_INSET,        "tile129") /* green frame, rust inset */ \
    X(TILE_GREEN_ELEVATOR,          "tile130") /* green door, white slots */ \
    X(TILE_GREY_ELEVATOR,           "tile131") /* grey door, white slots */ \
    X(TILE_GREY_DOORWAY,            "tile132") /* ribbed grey frame, dark opening */ \
    X(TILE_STUDDED_METAL,           "tile133") /* studded dark metal */

#define TILE_ENUM_ENTRY(name, file) name,

typedef enum {
    TILE_NONE = 0, // floor
    TILE_LIST(TILE_ENUM_ENTRY)
    TILE_COUNT
} TileTextureId;

#undef TILE_ENUM_ENTRY


bool texture_init(void);
void texture_teardown(void);
uint32_t texture_get_tile(TileTextureId id, int x, int y);

#endif //BULLETCASTER_TEXTURE_H
