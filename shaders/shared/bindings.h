//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

/*
 * Shader resource slots shared by C and GLSL.
 * Only #define with plain integers and // comments: must stay valid in both.
 */

#ifndef BULLETCASTER_BINDINGS_H
#define BULLETCASTER_BINDINGS_H

/*
 * Descriptor sets, fixed by SDL_GPU per stage
 */

#define BC_SET_VS_RESOURCES				        0	// vertex textures, storage buffers
#define BC_SET_VS_UNIFORMS				         1	// vertex uniform buffers
#define BC_SET_FS_RESOURCES				        2	// fragment samplers, storage buffers
#define BC_SET_FS_UNIFORMS				         3	// fragment uniform buffers

/*
 * Uniform buffer slots, same index in both stages
 */

#define BC_UBO_CAMERA					             0	// CameraUniforms, std140, 80 B

/*
 * Column pass: world.vert + columns.frag, one wall ray per screen column
 */

#define BC_COLUMNS_FS_TEX_MAP			       0	// sampler2D, tile ids
#define BC_COLUMNS_FS_SAMPLERS			      1	// sampler count
#define BC_COLUMNS_FS_STORAGE_BUFFERS	 0	// storage buffer count
#define BC_COLUMNS_FS_UNIFORM_BUFFERS	 1	// camera

/*
 * World pass: world.vert
 */

#define BC_WORLD_VS_SAMPLERS			        0	// fullscreen triangle, no resources
#define BC_WORLD_VS_STORAGE_BUFFERS		  0	// storage buffer count
#define BC_WORLD_VS_UNIFORM_BUFFERS		  0	// uniform buffer count

/*
 * World pass: world.frag
 */

#define BC_WORLD_FS_TEX_COLUMNS			     0	// sampler2D, column pass wall hits
#define BC_WORLD_FS_TEX_TILES			       1	// sampler2DArray, layer per TileTextureId
#define BC_WORLD_FS_SAMPLERS			        2	// sampler count
#define BC_WORLD_FS_STORAGE_BUFFERS		  0	// storage buffer count
#define BC_WORLD_FS_UNIFORM_BUFFERS		  1	// camera

/*
 * Sprite pass: sprite.vert
 */

#define BC_SPRITE_VS_SBO_INSTANCES		   0	// SpriteInstance[], std430, 32 B each
#define BC_SPRITE_VS_SAMPLERS			       0	// sampler count
#define BC_SPRITE_VS_STORAGE_BUFFERS	  1	// instances
#define BC_SPRITE_VS_UNIFORM_BUFFERS	  1	// camera

/*
 * Sprite pass: sprite.frag
 */

#define BC_SPRITE_FS_TEX_SPRITES		     0	// sampler2DArray, layer per SpriteTextureId
#define BC_SPRITE_FS_SAMPLERS			       1	// sampler count
#define BC_SPRITE_FS_STORAGE_BUFFERS	  0	// storage buffer count
#define BC_SPRITE_FS_UNIFORM_BUFFERS	  1	// camera, for the depth view

/*
 * Shared constants
 */

#define BC_TILE_TEXTURE_SIZE			        64	// must equal TILE_TEXTURE_WIDTH/HEIGHT
#define BC_WORLD_VERTEX_COUNT			       3	// world.vert fullscreen triangle
#define BC_SPRITE_VERTEX_COUNT			      6	// sprite.vert quad, two triangles

#endif //BULLETCASTER_BINDINGS_H
