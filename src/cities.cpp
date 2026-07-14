#include "cities.h"
#include "cities_data.h"
#include "geo.h"
#include <vector>
#include <math.h>
#include <string.h>

struct City { lv_point_t pos; char name[CITY_NAME_LEN]; uint8_t major; };
static std::vector<City> s_cities;

void cities_project(double homeLat, double homeLon, double rangeKm,
                    float cx, float cy, float rOuterPx) {
    s_cities.clear();
    if (rangeKm <= 0) return;

    const double rangeDeg  = rangeKm / 111.0;
    const double latMargin = rangeDeg * 1.05;
    const double cosLat    = cos(homeLat * M_PI / 180.0);
    const double lonMargin = latMargin / (cosLat < 0.15 ? 0.15 : cosLat);

    for (int i = 0; i < CITY_NUM; ++i) {
        const double lat = CITY_LAT[i] / (double)CITY_SCALE;
        const double lon = CITY_LON[i] / (double)CITY_SCALE;
        const double dlon = lon - homeLon;
        if (fabs(lat - homeLat) > latMargin) continue;
        if (fabs(dlon) > lonMargin && fabs(fabs(dlon) - 360.0) > lonMargin) continue;
        const double dist = geo::haversineKm(homeLat, homeLon, lat, lon);
        if (dist > rangeKm) continue;
        const double brg = geo::bearingDeg(homeLat, homeLon, lat, lon);
        const double rPx = (dist / rangeKm) * rOuterPx;
        const double a   = brg * M_PI / 180.0;
        City c;
        c.pos.x = (lv_coord_t)lroundf((float)(cx + rPx * sin(a)));
        c.pos.y = (lv_coord_t)lroundf((float)(cy - rPx * cos(a)));
        memcpy(c.name, CITY_NAME[i], CITY_NAME_LEN);
        c.major = CITY_MAJOR[i];
        s_cities.push_back(c);
    }
}

void cities_draw(lv_draw_ctx_t *ctx, lv_color_t color, lv_opa_t opa) {
    if (s_cities.empty()) return;

    lv_draw_rect_dsc_t sq;
    lv_draw_rect_dsc_init(&sq);
    sq.bg_color = color; sq.bg_opa = opa;   // square (not round) so it reads distinct from airport rings/dots

    lv_draw_label_dsc_t lbl;
    lv_draw_label_dsc_init(&lbl);
    lbl.color = color; lbl.opa = opa; lbl.font = &lv_font_montserrat_12;

    for (const City &c : s_cities) {
        if (c.major) {
            lv_area_t mk = { (lv_coord_t)(c.pos.x - 3), (lv_coord_t)(c.pos.y - 3),
                             (lv_coord_t)(c.pos.x + 3), (lv_coord_t)(c.pos.y + 3) };
            lv_draw_rect(ctx, &sq, &mk);
            if (c.name[0]) {
                lv_area_t la = { (lv_coord_t)(c.pos.x + 6), (lv_coord_t)(c.pos.y - 7),
                                 (lv_coord_t)(c.pos.x + 90), (lv_coord_t)(c.pos.y + 7) };
                lv_draw_label(ctx, &lbl, &la, c.name, NULL);
            }
        } else {
            lv_area_t d = { (lv_coord_t)(c.pos.x - 1), (lv_coord_t)(c.pos.y - 1),
                            (lv_coord_t)(c.pos.x + 1), (lv_coord_t)(c.pos.y + 1) };
            lv_draw_rect(ctx, &sq, &d);
        }
    }
}
