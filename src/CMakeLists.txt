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
        render/metrics_overlay.c
        render/raycast.c
        render/raycast_fallback.c
        render/shader.c
        render/texture.c
        render/video.c
        world/world.c
        world/tile.c
        world/sprite.c
)

target_include_directories(BulletCaster PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/private
)