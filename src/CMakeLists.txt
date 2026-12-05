# Relative paths here are relative to src/
target_sources(BulletCaster PRIVATE
        main.c
        audio/audio.c
        audio/audio_catalog.c
        audio/audio_effects_footstep.c
        core/clock.c
        core/metrics.c
        core/path.c
        core/rand.c
        input/input.c
        player/player.c
        player/player_movement.c
        player/player_view.c
        render/overlay/metrics_overlay.c
        render/frame.c
        render/frame_view.c
        render/renderer_2d.c
        render/renderer_3d.c
        render/raycast_fallback.c
        render/gpu/gpu_device.c
        render/gpu/gpu_resources.c
        render/gpu/gpu_pipeline.c
        render/gpu/passes.c
        render/gpu/scene.c
        render/gpu/shader.c
        render/gpu/passes/sprite_pass.c
        render/gpu/texture.c
        render/gpu/gpu.c
        render/gpu/gpu_upload.c
        render/gpu/passes/world_pass.c
        render/video.c
        world/world.c
        world/tile.c
        world/sprite.c
)

target_include_directories(BulletCaster PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/private
        ${PROJECT_SOURCE_DIR}/shaders/shared
)
