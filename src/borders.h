#pragma once
// Country border background for the radar scope. Same approach as coastline.h:
// project the embedded Natural Earth admin-0 boundary lines (borders_data.h) into
// screen polylines for the current scope, then draw them under the aircraft.
// Projection is done once per home/range change, never per frame.
#include <lvgl.h>

void borders_project(double homeLat, double homeLon, double rangeKm,
                     float cx, float cy, float rOuterPx);

void borders_draw(lv_draw_ctx_t *ctx, lv_color_t color, lv_opa_t opa, lv_coord_t width);
