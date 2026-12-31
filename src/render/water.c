#include "render/water.h"

static double light_x(const Frame *f, int i) { return f->light[i] == NIGHT ? f->moon.x : f->sun.x; }

void water_draw(Frame *f) {
    const Artwork *art = f->art;
    const Picture *pic = &art->picture;
    const Mood *m = &f->mood;
    float push[COLS], glitter[COLS], fine[COLS];
    gboolean shiny = m->cover < .9 && (f->light[0] < STORM || f->light[1] < STORM), foamy = m->storm > .3;
    for (int y = f->scene->horizon * 2; y < PIC_ROWS; y++) {
        int x0 = art->water_from[y], x1 = art->water_to[y];
        if (x0 >= x1) continue;
        f->touched[y] = TRUE;
        float depth = y / 2.0f - f->scene->shore, sway = 2 * MAX(3 + depth * .24 + m->storm * 4, 1),
            narrow = 1 / (7 + depth * .7);
        int g0 = COLS, g1 = 0; // where sun or moon can glitter
        if (shiny && depth >= 0) for (int i = 0; i < 2; i++) if (f->light[i] < STORM) {
            double mid = 2 * light_x(f, i), reach = 5.2 / narrow;
            g0 = MIN(g0, mid - reach - 1);
            g1 = MAX(g1, mid + reach + 2);
        }
        g0 = MAX(g0, x0);
        g1 = MIN(g1, x1);
        noise_row(push, x0, x1, f->clock * .25, 1 / 24.0, y / 2.0 / 1.3 - f->clock * (.5 + m->storm * .5));
        if (g0 < g1) {
            noise_row(glitter, g0, g1, -f->clock * .25, 1 / 14.0, y / 2.0 / .8 + f->clock * .5);
            noise_row(fine, g0, g1, 0, .2, y / 2.0 / .6 - f->clock * .6);
        }
        for (int x = x0; x < x1; x++) {
            if (pic->material[y][x] != LAKE) continue;
            int i = f->pick[y & 3][x & 3], from = x + (int)((push[x] - .5f) * sway + 64.5f) - 64;
            Light light = f->light[i];
            from = CLAMP(from, 0, COLS - 1);
            guint32 p = art->pixels[light][y][pic->material[y][from] == LAKE ? from : x];
            if (x >= g0 && x < g1 && light < STORM) {
                float away = (x / 2.0f - (float)light_x(f, i)) * narrow;
                if (fabsf(away) < 2.6f) {
                    guint32 glint = art->palette.paints[light].glint;
                    float shine = expf(-away * away) * 1.08f - (glitter[x] * .65f + fine[x] * .35f) * .98f;
                    if (shine > .42f) p = glint;
                    else if (shine > .28f) p = blend(p, glint, .6);
                    else if (shine > .13f) p = blend(p, glint, .28);
                }
            }
            if (foamy && push[x] > .8f && depth > 0) p = blend(p, 0xc4d2d6, m->storm * .5); // whitecaps
            frame_water(f, x, y, i, p);
        }
    }
}
