#pragma once
// Major city markers for the radar scope. Projects the embedded Natural Earth
// populated-places list (cities_data.h) like airports.h: cull to the scope,
// great-circle project, cache screen markers, draw in the static chrome layer.
// Major cities (capitals, >=1M pop) get a name label; minor ones are a faint dot.
// Projection is done only on a home/range change, never per frame.
#include <lvgl.h>

void cities_project(double homeLat, double homeLon, double rangeKm,
                    float cx, float cy, float rOuterPx);

void cities_draw(lv_draw_ctx_t *ctx, lv_color_t color, lv_opa_t opa);
