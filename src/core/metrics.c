#include "core/metrics.h"

#include <SDL3/SDL_timer.h>

#include <float.h>

static const double metrics_window_seconds = 0.5;

static double frequency = 0.0;

static Uint64 window_start = 0;
static Uint64 last_frame_start = 0;

static int window_frames = 0;
static double window_frame_sum = 0.0;
static double window_frame_min = DBL_MAX;
static double window_frame_max = 0.0;

static Uint64 section_start[METRICS_SECTION_COUNT];
static double window_section_sum[METRICS_SECTION_COUNT];

static MetricsSnapshot snapshot;

static double counter_to_seconds(const Uint64 ticks) {
    return (double) ticks / frequency;
}

static void reset_window(const Uint64 now) {
    window_start = now;
    window_frames = 0;
    window_frame_sum = 0.0;
    window_frame_min = DBL_MAX;
    window_frame_max = 0.0;

    for (int i = 0; i < METRICS_SECTION_COUNT; ++i) {
        window_section_sum[i] = 0.0;
    }
}

static void publish_window(void) {
    if (window_frames == 0 || window_frame_sum <= 0.0) return;

    const double frames = (double) window_frames;

    snapshot.fps = frames / window_frame_sum;
    snapshot.frame_ms_avg = window_frame_sum / frames * 1000.0;
    snapshot.frame_ms_min = window_frame_min * 1000.0;
    snapshot.frame_ms_max = window_frame_max * 1000.0;

    for (int i = 0; i < METRICS_SECTION_COUNT; ++i) {
        snapshot.section_ms[i] = window_section_sum[i] / frames * 1000.0;
    }
}

void metrics_init(void) {
    frequency = (double) SDL_GetPerformanceFrequency();
    snapshot = (MetricsSnapshot) {0};
    metrics_reset();
}

void metrics_reset(void) {
    last_frame_start = 0;
    reset_window(SDL_GetPerformanceCounter());
}

void metrics_frame_begin(void) {
    const Uint64 now = SDL_GetPerformanceCounter();

    if (last_frame_start != 0) {
        const double frame = counter_to_seconds(now - last_frame_start);

        window_frames++;
        window_frame_sum += frame;
        if (frame < window_frame_min) window_frame_min = frame;
        if (frame > window_frame_max) window_frame_max = frame;
    }
    last_frame_start = now;

    if (counter_to_seconds(now - window_start) >= metrics_window_seconds) {
        publish_window();
        reset_window(now);
    }
}

void metrics_section_begin(const MetricsSection section) {
    section_start[section] = SDL_GetPerformanceCounter();
}

void metrics_section_end(const MetricsSection section) {
    const Uint64 now = SDL_GetPerformanceCounter();
    window_section_sum[section] += counter_to_seconds(now - section_start[section]);
}

const MetricsSnapshot *metrics_get(void) {
    return &snapshot;
}
