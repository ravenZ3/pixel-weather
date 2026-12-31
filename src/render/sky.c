#include "render/sky.h"
#include "render/frame.h"
#include <string.h>

#define CLOUDS 9

void sky_init(Sky *s) { s->cloud_cover = s->cloud_drift = -1; }

// ---------- clouds ----------

static void puff(Sky *s, int i, double cx, double base, double wide) { // round lumps on a flat floor
    for (int j = 0; j < 26; j++) { // nine big ones, then small ones along the top
        gboolean big = j < 9;
        double at = big ? j / 4.0 - 1 : hash(i, j + 40) * 2 - 1, hill = 1 - at * at;
        double r = big ? MAX(1.5, wide * (.13 + .2 * hill) * (.75 + hash(i, j + 10) * .5)) : wide * (.05 + .07 * hash(i, j + 70));
        double px = cx + at * wide;
        double py = big ? base - r * (.35 + .3 * (1 - fabs(at))) : base - wide * (.12 + .38 * hill) * (.6 + .5 * hash(i, j + 90));
        for (int y = MAX(0, (py - r) * 2); y <= MIN(base * 2, SKY_H * 2 - 1); y++)
            for (int x = MAX(0, (px - r) * 2); x <= MIN(COLS - 1, (px + r) * 2); x++) {
                double dx = x / 2.0 - px, dy = y / 2.0 - py;
                if (dx * dx + dy * dy >= r * r) continue;
                double lit = .62 - (dy + dx * .35) / r * .5 - (y / 2.0 - base + wide * .4) / wide * .5
                    + (noise((x / 2.0 - cx) / 2.2, y / 3.0) - .5) * .3;
                s->cloud[y][x] = MAX(s->cloud[y][x] * .8, CLAMP(lit, .02, 1));
            }
    }
    for (int k = 0; k < 4; k++) { // thin streaks underneath
        int y = (int)(base * 2) - k;
        if (base * 2 - k >= SKY_H * 2) continue;
        for (int x = MAX(0, (cx - wide * 1.4) * 2); x <= MIN(COLS - 1, (cx + wide * 1.4) * 2); x++)
            if (fabs(x / 2.0 - cx + (k % 2 - .5) * 5) < wide * (1.4 - k * .13)) s->cloud[y][x] = MAX(s->cloud[y][x], .35);
    }
}

static void puff_clouds(Sky *s, double cover, double drift) {
    if (cover == s->cloud_cover && fabs(drift - s->cloud_drift) < .04) return; // they creep: about a pixel every other second
    s->cloud_cover = cover; s->cloud_drift = drift;
    memset(s->cloud, 0, sizeof s->cloud);
    for (int i = 0; i < CLOUDS; i++) {
        double here = smooth((cover * CLOUDS - i) * .8); // clouds grow in one by one as it gets cloudier
        if (here <= 0 || cover < .15) continue;
        double wide = (17 + hash(i, 1) * 15) * here, span = W + 90;
        double cx = fmod(hash(i * 7, 2) * 40 + i * 137 + drift * (6 + 5 * hash(i, 3)), span) - 45;
        puff(s, i, cx, 62 + (i * 5 % 9) * 4.6, wide);
    }
}

static void close_lid(Sky *s, double drift) {
    for (guint y = 0; y < G_N_ELEMENTS(s->lid); y++) for (guint x = 0; x < G_N_ELEMENTS(s->lid[0]); x++)
        s->lid[y][x] = fbm(x * CELL / 92.0 + drift * .05, y * CELL / 26.0) * 1.15 - .3 + .45 * y * CELL / (SKY_H * 2.0);
}

static void spread_mist(Sky *s, double fog_row, double clock) { // fog banks over the whole picture
    for (guint y = 0; y < G_N_ELEMENTS(s->mist); y++) for (guint x = 0; x < G_N_ELEMENTS(s->mist[0]); x++) {
        double uy = y * CELL / 2.0, low = exp(-pow((uy - fog_row) / 34, 2)), high = .3 + .2 * smooth((uy - 40) / 60);
        double bank = fbm(x * CELL / 110.0 + clock * .045, uy / 15 + 3) * .65
            + noise(x * CELL / 46.0 - clock * .03, uy / 7 + 40) * .35;
        s->mist[y][x] = CLAMP((bank - .3) * 2.1, 0, 1) * MAX(low, high) + low * .22;
    }
}

// ---------- the light around sun and moon ----------

static guint32 shine_tint(Light light) {
    switch (light) {
    case NIGHT: return 0xa9c8ee;
    case DUSK: return 0xffc868;
    case GOLDEN: return 0xffe29a;
    case DAWN: return 0xffe6c4;
    case FOG: return 0xfff4dc;
    default: return 0xfff6dc;
    }
}
static double shine_power(const Mood *m, Light light) {
    if (light == FOG) return m->night < .5 ? .75 : 0;
    return light >= STORM || m->cover > .9 ? 0 : 1 - m->cover * .35;
}

// A soft rim and a wide bloom that also washes over the land.
static void spread_shine(Sky *s, const Frame *f, int i) {
    Light light = f->light[i];
    gboolean moon = light == NIGHT;
    Point at = moon ? f->moon : f->sun;
    double power = shine_power(&f->mood, light);
    double is[5] = { light + 1, at.x, at.y, floor(power * 50), f->art->version };
    s->shine_color[i] = shine_tint(light);
    if (!memcmp(is, s->shine_for[i], sizeof is)) return;
    memcpy(s->shine_for[i], is, sizeof is);
    if (power <= 0) { memset(s->shine[i], 0, sizeof s->shine[i]); return; }

    double disc = moon ? 11 : light == FOG ? 13 : 14;
    double low = light == DUSK || light == DAWN ? 1 : light == GOLDEN || light == MORNING ? .75 : .5; // a low sun spreads further
    float fall[1200]; // by distance from the rim, in quarter units
    for (int k = 0; k < 1200; k++) {
        double d = k / 4.0;
        fall[k] = power * (moon ? .2 * exp(-d / 5) + .16 * exp(-d / 26) : light == FOG ? .2 * exp(-d / 20)
            : .2 * exp(-d / 7) + (.12 + .16 * low) * exp(-d / (22 + 20 * low)));
    }
    for (int y = 0; y < PIC_ROWS; y++) for (int x = 0; x < COLS; x++) {
        float dx = x / 2.0f - at.x, dy = y / 2.0f - at.y, d = sqrtf(dx * dx + dy * dy) - disc;
        int what = f->art->picture.material[y][x];
        float v = d >= 0 ? fall[MIN((int)(d * 4), 1199)] : what == AIR && light != FOG ? 0 : fall[0];
        s->shine[i][y][x] = 255 * v * (what == AIR ? 1 : what == FRONT ? .25f : .62f);
    }
}

// ---------- pixels ----------

void sky_prepare(Sky *s, const Frame *f, double hour) {
    const Mood *m = &f->mood;
    puff_clouds(s, MIN(m->cover, .75), f->clock * .06 + hour * 2.2);
    if (f->light[0] >= STORM || f->light[1] >= STORM) close_lid(s, f->clock * (.5 + m->storm * .9) + hour * 2.2);
    if (m->fog > 0) spread_mist(s, f->scene->fog_row, f->clock + hour * 9);
    for (int i = 0; i < 2; i++) spread_shine(s, f, i);
    memset(s->bare, 0, sizeof s->bare);
}

static guint32 lid_pixel(const Sky *s, const Frame *f, Light light, int x, int y, double grain) { // lighter toward the horizon
    const guint32 *sky = f->art->palette.colors[light].sky;
    int n = MIN(14, (int)(14 * CLAMP(grid_at(s->lid, x, y), 0, .999) + grain));
    guint32 p = n & 1 ? blend(sky[n / 2], sky[MIN(7, n / 2 + 1)], .5) : sky[n / 2];
    // a pale disc
    if (light == FOG && hypot(x / 2.0 - f->sun.x, y / 2.0 - f->sun.y) < 13 && f->mood.night < .5) p = blend(p, 0xfff6e0, .55);
    return p;
}
static guint32 moon_pixel(const Colors *c, double dx, double dy, double grain) { // seas, craters, a shaded rim
    double sea = fbm(dx / 6 + 20, dy / 6 + 7), v = 1 - smooth((sea - .5) * 9) * .3 - MAX(0, (dx + dy) / 11 - .55) * .5;
    if (fabs(hypot(dx + 3, dy - 5) - 1.6) < .4 || fabs(hypot(dx - 5, dy - 2) - 1.3) < .4) v -= .12;
    return blend(0x8d96a0, c->ink[3], floor(CLAMP(v, 0, 1) * 6 + grain) / 7);
}
static double distance(double dx, double dy, double reach) { return fabs(dx) < reach && fabs(dy) < reach ? hypot(dx, dy) : 99; }

guint32 sky_pixel(Sky *s, const Frame *f, Light light, int x, int y, double grain, guint32 row) {
    if (light >= STORM) return lid_pixel(s, f, light, x, y, grain);
    const Colors *c = &f->art->palette.colors[light];
    double ux = x / 2.0, uy = y / 2.0;
    float cloud = y < SKY_H * 2 ? s->cloud[y][x] : 0;
    guint32 p = row;
    if (f->mood.cover <= .9) { // else neither sun nor moon
        if (light == NIGHT) {
            double dx = ux - f->moon.x, dy = uy - f->moon.y, d = distance(dx, dy, 40);
            if (d < 11) p = moon_pixel(c, dx, dy, grain);
            else if (d > 17 && y < 210 && cloud <= 0) s->bare[y][x] = 1;
        } else if (distance(ux - f->sun.x, uy - f->sun.y, 60) < 14) p = c->ink[3];
    }
    if (cloud > 0) p = blend(c->cloud[0], c->cloud[1], CLAMP((int)(cloud * 4 + grain * .9), 0, 4) / 4.0);
    return p;
}
