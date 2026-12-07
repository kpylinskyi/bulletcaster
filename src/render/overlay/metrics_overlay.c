#include "render/overlay/metrics_overlay.h"
#include "render/renderer_2d.h"
#include "render/renderer_3d.h"
#include "render/video.h"
#include "core/metrics.h"

void metrics_overlay_draw(void) {
    const MetricsSnapshot *m = metrics_get();

    renderer_2d_debug_text("FPS     %6.1f", m->fps);
    renderer_2d_debug_text("frame   %6.2f ms", m->frame_ms_avg);
    renderer_2d_debug_text("  min   %6.2f ms", m->frame_ms_min);
    renderer_2d_debug_text("  max   %6.2f ms", m->frame_ms_max);
    renderer_2d_debug_text("update  %6.2f ms", m->section_ms[METRICS_SECTION_UPDATE]);
    renderer_2d_debug_text("submit  %6.2f ms", m->section_ms[METRICS_SECTION_SUBMIT]);
    renderer_2d_debug_text("present %6.2f ms", m->section_ms[METRICS_SECTION_PRESENT]);
    renderer_2d_debug_text("upload  %6.2f KB", (double) renderer_3d_get_upload_bytes() / 1024.0);
    renderer_2d_debug_text("res     %dx%d", video_get_width(), video_get_height());

    if (renderer_3d_get_depth_view()) {
        renderer_2d_debug_text("depth view ON (F4)");
    }
}
