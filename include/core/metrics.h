#ifndef BULLETCASTER_METRICS_H
#define BULLETCASTER_METRICS_H

typedef enum {
    METRICS_SECTION_UPDATE,
    METRICS_SECTION_RENDER,
    METRICS_SECTION_PRESENT,
    METRICS_SECTION_COUNT
} MetricsSection;

typedef struct {
    double fps;
    double frame_ms_avg;
    double frame_ms_min;
    double frame_ms_max;
    // average time per frame spent in each section
    double section_ms[METRICS_SECTION_COUNT];
} MetricsSnapshot;

void metrics_init(void);
void metrics_reset(void);

// call once at the start of every frame
void metrics_frame_begin(void);

void metrics_section_begin(MetricsSection section);
void metrics_section_end(MetricsSection section);

// values averaged over the last completed sample window
const MetricsSnapshot *metrics_get(void);

#endif //BULLETCASTER_METRICS_H
