//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_SPRITE_H
#define BULLETCASTER_SPRITE_H

#define SPRITE_TEXTURE_WIDTH  64
#define SPRITE_TEXTURE_HEIGHT 64

// Macro entries pair sprite IDs with their asset filenames (without extensions).
#define SPRITE_LIST(X) \
    X(SPRITE_ACIDSPIT,		"acidspit")		/* acid spit effect */ \
    X(SPRITE_BLOODSPR,		"bloodspr")		/* blood spray effect */ \
    X(SPRITE_BRAIN,		    "brain")		/* brain */ \
    X(SPRITE_CEIL_GRASS,	"ceil_grass")	/* grass ceiling */ \
    X(SPRITE_CEIL_SLAB,		"ceil_slab")	/* slab ceiling */ \
    X(SPRITE_COBRA0,		"cobra0")		/* cobra frame 0 */ \
    X(SPRITE_COBRA1,		"cobra1")		/* cobra frame 1 */ \
    X(SPRITE_COBRA2,		"cobra2")		/* cobra frame 2 */ \
    X(SPRITE_COBRAATT0,		"cobraatt0")	/* cobra attack frame 0 */ \
    X(SPRITE_COBRAATT1,		"cobraatt1")	/* cobra attack frame 1 */ \
    X(SPRITE_COBRAATT2,		"cobraatt2")	/* cobra attack frame 2 */ \
    X(SPRITE_COBRAHIT0,		"cobrahit0")	/* cobra hit frame 0 */ \
    X(SPRITE_COBRAHIT1,		"cobrahit1")	/* cobra hit frame 1 */ \
    X(SPRITE_COBRAHIT2,		"cobrahit2")	/* cobra hit frame 2 */ \
    X(SPRITE_COBRAHIT3,		"cobrahit3")	/* cobra hit frame 3 */ \
    X(SPRITE_COBRAHIT4,		"cobrahit4")	/* cobra hit frame 4 */ \
    X(SPRITE_COLUMN,		"column")		/* column */ \
    X(SPRITE_CRATE,		    "crate")		/* crate */ \
    X(SPRITE_CRICKET,		"cricket")		/* cricket */ \
    X(SPRITE_D_BIN,		    "d_bin")		/* bin */ \
    X(SPRITE_D_FILEBIN,		"d_filebin")	/* file bin */ \
    X(SPRITE_D_GRASS,		"d_grass")		/* grass */ \
    X(SPRITE_D_LAMP,		"d_lamp")		/* lamp */ \
    X(SPRITE_D_SLAB,		"d_slab")		/* slab */ \
    X(SPRITE_D_TABLE,		"d_table")		/* table */ \
    X(SPRITE_D_TREE,		"d_tree")		/* tree */ \
    X(SPRITE_FAT0,		    "fat0")			/* fat creature frame 0 */ \
    X(SPRITE_FAT1,		    "fat1")			/* fat creature frame 1 */ \
    X(SPRITE_FATATT0,		"fatatt0")		/* fat creature attack frame 0 */ \
    X(SPRITE_FATATT1,		"fatatt1")		/* fat creature attack frame 1 */ \
    X(SPRITE_FATHIT0,		"fathit0")		/* fat creature hit frame 0 */ \
    X(SPRITE_FATHIT1,		"fathit1")		/* fat creature hit frame 1 */ \
    X(SPRITE_FATHIT2,		"fathit2")		/* fat creature hit frame 2 */ \
    X(SPRITE_FATHIT3,		"fathit3")		/* fat creature hit frame 3 */ \
    X(SPRITE_FATHIT4,		"fathit4")		/* fat creature hit frame 4 */ \
    X(SPRITE_FIREBALL0,		"fireball0")	/* fireball frame 0 */ \
    X(SPRITE_FLY0,		    "fly0")			/* fly frame 0 */ \
    X(SPRITE_FLY1,		    "fly1")			/* fly frame 1 */ \
    X(SPRITE_FROG0,		    "frog0")		/* frog frame 0 */ \
    X(SPRITE_FROG1,		    "frog1")		/* frog frame 1 */ \
    X(SPRITE_FROG2,		    "frog2")		/* frog frame 2 */ \
    X(SPRITE_FROG3,		    "frog3")		/* frog frame 3 */ \
    X(SPRITE_FROG4,		    "frog4")		/* frog frame 4 */ \
    X(SPRITE_GIB0,		    "gib0")			/* gib frame 0 */ \
    X(SPRITE_GIB1,		    "gib1")			/* gib frame 1 */ \
    X(SPRITE_GIB2,		    "gib2")			/* gib frame 2 */ \
    X(SPRITE_GIB3,		    "gib3")			/* gib frame 3 */ \
    X(SPRITE_GRENADE,		"grenade")		/* grenade */ \
    X(SPRITE_I_AMMOBOX,		"i_ammobox")	/* ammunition box pickup */ \
    X(SPRITE_I_ARMOR,		"i_armor")		/* armor pickup */ \
    X(SPRITE_I_BONUS,		"i_bonus")		/* bonus pickup */ \
    X(SPRITE_I_CLIP,		"i_clip")		/* ammunition clip pickup */ \
    X(SPRITE_I_FIREBALL,	"i_fireball")	/* fireball pickup */ \
    X(SPRITE_I_FUEL,		"i_fuel")		/* fuel pickup */ \
    X(SPRITE_I_GRENADE,		"i_grenade")	/* grenade pickup */ \
    X(SPRITE_I_HEALTH,		"i_health")		/* health pickup */ \
    X(SPRITE_I_KEYBLUE,		"i_keyblue")	/* blue key pickup */ \
    X(SPRITE_I_KEYGREEN,	"i_keygreen")	/* green key pickup */ \
    X(SPRITE_I_KEYRED,		"i_keyred")		/* red key pickup */ \
    X(SPRITE_I_NUKE,		"i_nuke")		/* nuke pickup */ \
    X(SPRITE_I_NUKER,		"i_nuker")		/* nuker pickup */ \
    X(SPRITE_I_PISTOL,		"i_pistol")		/* pistol pickup */ \
    X(SPRITE_I_RIFLE,		"i_rifle")		/* rifle pickup */ \
    X(SPRITE_I_SPAWN,		"i_spawn")		/* spawn item */ \
    X(SPRITE_I_SPAWNER,		"i_spawner")	/* spawner item */ \
    X(SPRITE_INSECT0,		"insect0")		/* insect frame 0 */ \
    X(SPRITE_INSECT1,		"insect1")		/* insect frame 1 */ \
    X(SPRITE_INSECT2,		"insect2")		/* insect frame 2 */ \
    X(SPRITE_INSECTATT0,	"insectatt0")	/* insect attack frame 0 */ \
    X(SPRITE_INSECTATT1,	"insectatt1")	/* insect attack frame 1 */ \
    X(SPRITE_INSECTHIT0,	"insecthit0")	/* insect hit frame 0 */ \
    X(SPRITE_INSECTHIT1,	"insecthit1")	/* insect hit frame 1 */ \
    X(SPRITE_INSECTHIT2,	"insecthit2")	/* insect hit frame 2 */ \
    X(SPRITE_INSECTHIT3,	"insecthit3")	/* insect hit frame 3 */ \
    X(SPRITE_MUTANT0,		"mutant0")		/* mutant frame 0 */ \
    X(SPRITE_MUTANT1,		"mutant1")		/* mutant frame 1 */ \
    X(SPRITE_MUTANT2,		"mutant2")		/* mutant frame 2 */ \
    X(SPRITE_MUTATT0,		"mutatt0")		/* mutant attack frame 0 */ \
    X(SPRITE_MUTATT1,		"mutatt1")		/* mutant attack frame 1 */ \
    X(SPRITE_MUTHIT0,		"muthit0")		/* mutant hit frame 0 */ \
    X(SPRITE_MUTHIT1,		"muthit1")		/* mutant hit frame 1 */ \
    X(SPRITE_MUTHIT2,		"muthit2")		/* mutant hit frame 2 */ \
    X(SPRITE_MUTHIT3,		"muthit3")		/* mutant hit frame 3 */ \
    X(SPRITE_PLASMBALL,		"plasmball")	/* plasma ball */ \
    X(SPRITE_ROBOT0,		"robot0")		/* robot frame 0 */ \
    X(SPRITE_ROBOT1,		"robot1")		/* robot frame 1 */ \
    X(SPRITE_ROBOT2,		"robot2")		/* robot frame 2 */ \
    X(SPRITE_ROBOTATT0,		"robotatt0")	/* robot attack frame 0 */ \
    X(SPRITE_ROBOTATT1,		"robotatt1")	/* robot attack frame 1 */ \
    X(SPRITE_ROBOTHIT0,		"robothit0")	/* robot hit frame 0 */ \
    X(SPRITE_SCRAP0,		"scrap0")		/* scrap frame 0 */ \
    X(SPRITE_SHARD,		    "shard")		/* shard */ \
    X(SPRITE_WASP0,		    "wasp0")		/* wasp frame 0 */ \
    X(SPRITE_WASP1,		    "wasp1")		/* wasp frame 1 */ \
    X(SPRITE_WASP2,		    "wasp2")		/* wasp frame 2 */ \
    X(SPRITE_WASP3,		    "wasp3")		/* wasp frame 3 */ \
    X(SPRITE_WASP5,		    "wasp5")		/* wasp frame 5 */

#define SPRITE_ENUM_ENTRY(name, file) name,

typedef enum {
    SPRITE_NONE = 0,
    SPRITE_LIST(SPRITE_ENUM_ENTRY)
    SPRITE_COUNT
} SpriteTextureId;

#undef SPRITE_ENUM_ENTRY

typedef struct {
    double x;
    double y;
    SpriteTextureId texture;
} Sprite;

const char *sprite_asset_path(SpriteTextureId id);

#endif //BULLETCASTER_SPRITE_H
