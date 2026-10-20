//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_FRAME_VIEW_H
#define BULLETCASTER_FRAME_VIEW_H

typedef struct FrameView {
    double pos_x, pos_y, dir_x, dir_y, plane_x, plane_y;
    double camera_height, focal_length, horizon_y;
    double roll, shear;
    int width, height;
} FrameView;

void frame_view_build(FrameView *view);

#endif //BULLETCASTER_FRAME_VIEW_H
