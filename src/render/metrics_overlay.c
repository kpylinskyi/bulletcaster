#include "render/metrics_overlay.h"
#include "render/raycast.h"
#include "render/video.h"
#include "core/metrics.h"

void metrics_overlay_draw(void) {
    const MetricsSnapshot *m = metrics_get();

    video_debug_text("FPS     %6.1f", m->fps);
    video_debug_text("frame   %6.2f ms", m->frame_ms_avg);
    video_debug_text("  min   %6.2f ms", m->frame_ms_min);
    video_debug_text("  max   %6.2f ms", m->frame_ms_max);
    video_debug_text("update  %6.2f ms", m->section_ms[METRICS_SECTION_UPDATE]);
    video_debug_text("render  %6.2f ms", m->section_ms[METRICS_SECTION_RENDER]);
    video_debug_text("present %6.2f ms", m->section_ms[METRICS_SECTION_PRESENT]);
    video_debug_text("res     %dx%d", video_get_width(), video_get_height());

    if (raycast_get_depth_view()) {
        video_debug_text("depth view ON (F4)");
    }
}
