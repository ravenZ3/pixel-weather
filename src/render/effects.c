#include "render/effects.h"
#include <string.h>

// ---------- stars and birds ----------

#define STAR 0xfbeec4
typedef struct { short x, y; gboolean big; float size, beat; } Star;

static int find_stars(Star *stars, int most) {
    int n = 0;
    for (int y = 0; y < 210; y++) for (int x = 0; x < COLS; x++) {
        double v = hash(x, y);
        if (v > .9977 && n < most) stars[n++] = (Star){ x, y, v > .99985, hash(y, x), v * 90000 };
    }
    return n;
}

void draw_stars(Frame *f) { // they twinkle slowly, each in its own time
    static Star stars[700];
    static int n;
    if (f->light[0] != NIGHT && f->light[1] != NIGHT) return;
    if (!n) n = find_stars(stars, G_N_ELEMENTS(stars));
    for (int i = 0; i < n; i++) {
        const Star *s = &stars[i];
        if (!f->sky->bare[s->y][s->x]) continue;
        if (!s->big) {
            fleck(f, s->x, s->y, STAR, s->size * (.6 + .4 * floor(3 * sin(f->clock * 1.2 + s->beat)) / 3));
            continue;
        }
        fleck(f, s->x, s->y, STAR, 1);
        fleck(f, s->x - 1, s->y, STAR, .45); fleck(f, s->x + 1, s->y, STAR, .45);
        fleck(f, s->x, s->y - 1, STAR, .45); fleck(f, s->x, s->y + 1, STAR, .45);
    }
}

void draw_birds(Frame *f) {
    const Mood *m = &f->mood;
    if (m->night >= .5 || m->rain > 0 || m->snow > 0 || m->fog >= .5) return;
    guint32 ink = f->art->palette.colors[f->light[0]].ink[0];
    for (int i = 0; i < (m->cover >= 1 ? 3 : 5); i++) {
        double beat = sin(f->clock * 5 + i * 2);
        int bx = (fmod(f->clock * 1.5 + 95 + i * 13 + hash(i, 3) * 6, W + 40) - 20) * 2, by = (50 + hash(i, 4) * 12) * 2,
            span = 5 + i % 3;
        for (int x = -span; x <= span; x++) {
            double u = abs(x) / (double)span;
            int y = by - (int)round(beat * 4 * u - 2.5 * u * u + (beat > 0 ? 1.5 * sin(u * G_PI) : 0));
            for (int j = 0; j < (u < .5 ? 2 : 1); j++)
                if (open_sky(&f->art->picture, bx + x, y + j)) fleck(f, bx + x, y + j, ink, 1);
        }
    }
}

// ---------- lightning ----------

static void flash(Frame *f) {
    memset(f->touched, TRUE, PIC_ROWS);
    for (int y = 0; y < PIC_ROWS; y++) for (int x = 0; x < COLS; x++) {
        int m = f->art->picture.material[y][x];
        guint32 *p = &f->pixels[y * COLS + x];
        if (f->ink[y][x] == NO_INK) *p = 0xff000000 | blend(*p, 0xd5e2f0, m == AIR ? .42 : m == FRONT ? 0 : .22);
    }
}
static void fork_off(Frame *f, double x, int y) {
    double side = hash((int)x, y) > .5 ? 1 : -1;
    for (int j = 0; j < 38; j++) {
        x += side * (.5 + (hash(y, j / 4) - .3) * 1.6);
        if (open_sky(&f->art->picture, x, y + j)) fleck(f, x, y + j, 0xffffff, .9 - j * .015);
    }
}
void draw_lightning(Frame *f) {
    int beat = f->clock * 5;
    if (f->mood.storm <= .6 || hash(beat, 77) <= .965) return;
    flash(f);
    double x = 190 + hash(beat, 5) * 90, lean = 0;
    for (int y = 60; y < 236; y++) {
        if (y % 7 == 0) lean = (hash((int)x, y) - .5) * 3.4;
        x = CLAMP(x + lean, 6, COLS - 8);
        for (int j = -3; j < 6; j++)
            if (open_sky(&f->art->picture, x + j, y)) fleck(f, x + j, y, 0xffffff, j >= 0 && j < 3 ? 1 : .3);
        if (hash(y, (int)x) > .95) fork_off(f, x, y);
    }
}

// ---------- rain and snow ----------

static void falling_drops(Frame *f, double dimmer) { // three depths: far rain is short, faint and slow
    double rain = f->mood.rain, wind = .22 + rain * .12 + f->mood.storm * .3;
    for (int i = 0, n = 40 + rain * 420; i < n; i++) {
        int near = i % 8 == 0 ? 2 : i % 8 < 4 ? 1 : 0;
        double p = hash(i, 1) + f->clock * (.8 + near * .35 + hash(i, 2) * .3) * (.75 + rain * .4), q = fmod(p, 1);
        int len = (6 + near * 5 + i % 5) * (.55 + rain * .6), y = q * (PIC_ROWS + 30) - 30;
        int x = hash(i, (int)p + 9) * (COLS + PIC_ROWS * wind) - q * PIC_ROWS * wind;
        double a = (near == 2 ? .62 : near ? .4 : .24) * dimmer;
        for (int j = 0; j < len; j++) fleck(f, x - j * wind, y + j, 0xdfe9ec, a * (.45 + .55 * j / len));
    }
}
static gboolean drops_splash_on(int m) { // not on water, nor on what is far away
    return m != FAR && m != HILL && m != LAKE && m != CLIFF && m != MEADOW && m != FALL && m != CAP;
}
static void splashes(Frame *f, double dimmer) { // along roofs and walls
    for (int i = 0, n = f->mood.rain * 90; i < n; i++) {
        double p = hash(i, 12) + f->clock * 2.6;
        int x = 40 + hash(i, (int)p + 21) * (COLS - 80), y = f->art->skyline[x], r = fmod(p, 1) * 3;
        if (fmod(p, 1) > .7 || !drops_splash_on(f->art->picture.material[y][x])) continue;
        fleck(f, x - r, y - 1 - (r == 1), 0xe6eef0, .6 * dimmer);
        fleck(f, x + r, y - 1 - (r == 1), 0xe6eef0, .6 * dimmer);
    }
}
static void rings(Frame *f, double dimmer) { // on the water
    const Scene *s = f->scene;
    if (s->rings_depth <= 0) return;
    for (int i = 0, n = 6 + f->mood.rain * 44; i < n; i++) {
        double p = hash(i, 6) + f->clock * .9, q = fmod(p, 1), r = 2 + q * 11;
        int cx = hash(i, (int)p + 50) * COLS, cy = s->rings_top * 2 + hash(i, (int)p + 80) * s->rings_depth * 2;
        for (int j = 0; j < 44; j++) {
            int x = cx + r * cos(j * .1428), y = cy + r * .32 * sin(j * .1428);
            if (water(&f->art->picture, x, y)) fleck(f, x, y, 0xcfdde0, (1 - q) * .75 * dimmer);
        }
    }
}
void draw_rain(Frame *f) {
    if (f->mood.rain <= 0) return;
    double dimmer = f->dim[0] ? .6 : 1;
    falling_drops(f, dimmer);
    splashes(f, dimmer);
    rings(f, dimmer);
}

void draw_snow(Frame *f) {
    double snow = f->mood.snow;
    for (int i = 0, n = snow * 520; i < n; i++) {
        int r = i % 11 == 0 ? 3 : i % 3 == 0 ? 2 : 1; // size of the flake
        double p = fmod(hash(i, 1) + f->clock * (.035 + r * .022 + hash(i, 2) * .02), 1);
        int x = hash(i, 9) * COLS + sin(f->clock * .7 + i) * 5 * r - p * 40 * snow, y = p * PIC_ROWS;
        if (x < 0) x += COLS;
        for (int v = 0; v < r; v++) for (int u = 0; u < r; u++)
            if (r < 3 || u == 1 || v == 1) fleck(f, x + u, y + v, 0xffffff, r == 1 ? .6 : r == 2 ? .85 : 1);
    }
}
