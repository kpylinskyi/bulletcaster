/* Camera uniforms shared by the world and sprite passes.
 * Must match CameraUniforms declared in private/render/gpu_types.h (std140).
 * Define CAMERA_SET before including: 1 for vertex shaders, 3 for fragment shaders.
 * Used by the column, world and sprite passes.
 */

layout(std140, set = CAMERA_SET, binding = 0) uniform Camera {
    vec4 pos_dir;      // xy: position, zw: direction
    vec4 plane_screen; // xy: camera plane, zw: screen size in pixels
    vec4 projection;   // x: camera height, y: focal length, z: horizon row, w: depth far plane
    ivec4 surfaces;    // x: ceiling tile, y: floor tile, zw: map size
    ivec4 debug;       // x: 1 for the depth view (F4)
} camera;

#define CAMERA_POS          (camera.pos_dir.xy)
#define CAMERA_DIR          (camera.pos_dir.zw)
#define CAMERA_PLANE        (camera.plane_screen.xy)
#define SCREEN_SIZE         (camera.plane_screen.zw)
#define CAMERA_HEIGHT       (camera.projection.x)
#define FOCAL_LENGTH        (camera.projection.y)
#define HORIZON_Y           (camera.projection.z)
#define DEPTH_FAR           (camera.projection.w)
#define CEILING_TILE        (camera.surfaces.x)
#define FLOOR_TILE          (camera.surfaces.y)
#define MAP_SIZE            (camera.surfaces.zw)
#define DEPTH_VIEW          (camera.debug.x != 0)

// distance in tiles where the depth view fades to black
#define DEPTH_VIEW_RANGE 24.0

vec3 depth_view_color(float distance) {
    return vec3(1.0 - clamp(distance / DEPTH_VIEW_RANGE, 0.0, 1.0));
}
