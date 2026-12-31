#include "art/brushes.h"
#include "render/frame.h"
#include "scenes/scene.h"

// ---------- drawing the coast ----------
#define SEA 122
#define DEEP 158 // no rock starts below this row

// where the sand begins
static double beach(double x) {
    return 166 - 5 * smooth((x - 120) / 90) + 2.5 * smooth((60 - x) / 60) + (noise(x / 13, 71) - .5) * 3;
}

static guint8 surf[PIC_ROWS][COLS]; // water right under a rock, by distance: it foams there

// A sea stack: columns of basalt, lit from the left, wet and dark at the foot, green on top. An arch leaves a hole.
static void stack(Picture *pic, double cx, double r, double top, double foot, double lean, double arch_x, double arch_r,
    double arch_h) {
    for (double y = top - 3; y < foot; y += .5) {
        double k = CLAMP((y - top) / (foot - top), 0, 1), w = r * (.5 + .5 * pow(k, .8)), mid = cx + lean * (1 - k);
        double l = mid - w - (noise(y / 5, cx) - .5) * r * .34, e = mid + w + (noise(y / 4, cx + 9) - .5) * r * .34;
        for (double x = half(l); x < e; x += .5) {
            double crown = top + (noise(x / 3.5, cx + 20) - .5) * 6 + pow(fabs(x - mid) / (w + .1), 3) * 5, u = (x - l) / (e - l);
            if (y < crown) continue;
            double ax = (x - arch_x) / MAX(arch_r, .1), ay = (foot - y) / MAX(arch_h, .1);
            if (arch_r > 0 && fabs(ax) < 1 && ay < sqrt(1 - ax * ax) + (noise(x, y / 2) - .5) * .12) continue;
            double column = noise(x / 1.5 + (y - top) * .05, y / 13 + cx), ledge = noise(x / 6, y / 2.1 + cx), t = u < .16 ? .95
                : .84 - u * .74;
            t += (column - .5) * .55 + (ledge - .5) * .3;
            if (column < .3) t -= .2;
            if (arch_r > 0 && ax >= 1 && ax < 1.35 && ay < .9) t = .85; // light through the arch
            if (y > foot - 4 - noise(x / 2, 5) * 2) t = t * .4;
            double moss = 3 + noise(x / 2, cx + 40) * 6 - (y - crown);
            put(pic, x, y, moss > 0 ? GRASS : ROCK, moss > 0 ? .85 - u * .55 + speck(x, y) * .3 : t + speck(x, y) * .1);
        }
    }
}

static double ground(const Picture *pic, double x) { // the top of whatever stands here
    for (double y = 60; y < DEEP; y += .5) if (mat_at(pic, x, y) == ROCK || mat_at(pic, x, y) == GRASS) return y;
    return DEEP;
}

// firs standing on whatever rock is there
static void grove(Picture *pic, double x0, double x1, double step, double low, double high, int seed) {
    for (double x = x0; x < x1; x += step * (.7 + hash(x * 2, seed) * .6)) {
        double size = low + hash(x * 2, seed + 1) * (high - low), mid = 1 - fabs((x - x0) / (x1 - x0) - .5);
        fir(pic, half(x), ground(pic, x) + 1.5, size * (.55 + .5 * mid), HILL, .3 + hash(x * 2, seed + 2) * .35);
    }
}

static void driftwood(Picture *pic, double x0, double y0, double len, double thick, double slope, int m) {
    for (double u = 0; u < len; u += .25) {
        double y = y0 + u * slope + (noise(u / 6, x0) - .5) * 1.6, w = thick * (1 - .45 * u / len);
        for (double v = 0; v < w; v += .5)
            put(pic, x0 + u, y - v, m, m == FRONT ? 0 : v >= w - .5 ? 1 : v < .5 ? .1
                : .82 - .5 * (1 - v / w) + (noise(u / 3, v * 2 + x0) - .5) * .5);
    }
}

static void build(Picture *pic) {
    for (double x = 0; x < W; x += .5) { // headlands fading into the distance
        double a = SEA - 15 * smooth((x - 128) / 60) - (noise(x / 9, 31) - .3) * 6 * smooth((x - 118) / 26) - noise(x / 1.3,
            32) * 2 * smooth((x - 124) / 12);
        double b = SEA - 8 * smooth((36 - x) / 34) - noise(x / 7, 33) * 4 * smooth((44 - x) / 26);
        for (double y = half(a); y < SEA; y += .5) put(pic, x, y, FAR, .75 - (x - 128) * .003 + (noise(x / 3, y / 3) - .5) * .4);
        for (double y = half(b); y < SEA; y += .5) put(pic, x, y, FAR, .55 + (noise(x / 3, y / 3 + 9) - .5) * .3);
        double c = SEA + 1 - 11 * smooth((x - 160) / 40) - noise(x / 5, 35) * 4 * smooth((x - 152) / 16);
        for (double y = half(c); y < SEA + 1; y += .5) put(pic, x, y, FAR, .12 + (noise(x / 2, y / 2) - .5) * .12);
    }
    box(pic, 0, W, SEA, PIC_H, LAKE, 0);

    stack(pic, 121, 3.4, 113, 128, 0, 0, 0, 0); // far ones first
    stack(pic, 130, 2.2, 117, 127, .5, 0, 0, 0);
    stack(pic, 152, 13, 101, 134, 2, 148, 5.2, 21);
    grove(pic, 145, 163, 2.6, 5, 10, 300);
    stack(pic, 20, 6, 108, 135, 1.5, 0, 0, 0);
    grove(pic, 17, 26, 2.4, 4, 8, 310);
    stack(pic, 44, 4.2, 103, 140, -1.5, 0, 0, 0);
    stack(pic, 70, 19, 88, 143, -2, 0, 0, 0); // the big one
    grove(pic, 57, 81, 2.1, 8, 16, 320);
    stack(pic, 94, 3.6, 109, 145, 1.5, 0, 0, 0);
    stack(pic, 100, 1.8, 126, 146, 0, 0, 0, 0);
    stack(pic, 34, 2.6, 131, 144, 0, 0, 0, 0);

    // the near bluff: forest, keeper's house, lighthouse
    static const double bluff[][2] = { { 171, 157 }, { 174, 149 }, { 177, 141 }, { 180, 131 }, { 184, 121 }, { 188, 115 },
        { 194, 112 }, { 214, 111 }, { 222, 107 }, { 230.5, 104 } };
    crag(pic, bluff, G_N_ELEMENTS(bluff), 150);
    for (double x = 184; x < W; x += .5)
        for (double y = half(along(bluff, G_N_ELEMENTS(bluff), x)) - .5, end = y + 3 + noise(x / 2, 44) * 4; y < end; y += .5)
            put(pic, x, y, GRASS, .85 - (end - y < 2 ? .5 : 0) + speck(x, y) * .3);
    grove(pic, 207, 231, 2.2, 15, 27, 330);
    grove(pic, 213, 231, 2.6, 9, 15, 340);
    EACH(203, 213, 104.5, 112) { // house
        double roof = 104.5 + fabs(x - 204) * 0;
        if (y < 108) {
            if (x > 203 + (108 - y) * .3 && x < 213 - (108 - y) * .3) shingles(pic, x, y, roof, .75 - (x - 203) * .03);
        }
        else if (x >= 203.5 && x < 212.5) put(pic, x, y, STONE, y < 108.5 ? .1 : x < 204 ? 1 : .72 - (x - 203) * .02);
    }
    box(pic, 210, 211, 102.5, 105, STONE, .5);
    window(pic, 205, 109, 1, 1.5); window(pic, 207.5, 109, 1, 1.5); window(pic, 210, 109, 1, 1.5);
    for (double y = 90; y < 113; y += .5) { // tower, wider at the foot, with a red band
        double w = 2.3 + (y - 90) * .055;
        for (double x = half(196.5 - w); x < 196.5 + w; x += .5) {
            double u = (x - 196.5 + w) / (2 * w);
            put(pic, x, y, y >= 97 && y < 102 ? ROOF : STONE, (u < .3 ? 1 : 1.05 - u * .85));
        }
    }
    window(pic, 196, 104, 1, 2); window(pic, 196, 94, 1, 2);
    box(pic, 193, 200, 89, 90, STONE, .95); box(pic, 193, 200, 90, 90.5, STONE, .1);
    for (double x = 193; x < 200; x += 1) put(pic, x, 88, ROOF, .1);
    box(pic, 194.5, 198.5, 85, 89, WINDOW, .001);
    box(pic, 194.5, 195, 85, 89, ROOF, .1); box(pic, 198, 198.5, 85, 89, ROOF, .05);
    for (double y = 81.5; y < 85; y += .5) {
        double w = .4 + (y - 81.5) * .75;
        for (double x = half(196.5 - w); x < 196.5 + w; x += .5) put(pic, x, y, ROOF, x < 196.5 ? .85 : .3);
    }
    box(pic, 196, 196.5, 80, 81.5, ROOF, .2);

    // foam lives where rock meets water
    memset(surf, 0, sizeof surf);
    for (int x = 0; x < COLS; x++) for (int y = SEA * 2, since = 99; y < PIC_ROWS; y++) {
        if (pic->material[y][x] == ROCK) since = 0; else if (pic->material[y][x] == LAKE && since < 6) surf[y][x] = ++since;
    }

    // sand, pebbles, logs
    for (double x = 0; x < W; x += .5) for (double y = half(beach(x)); y < PIC_H; y += .5) {
        double wet = y - beach(x);
        put(pic, x, y, SAND, (wet < 5 ? .16 + wet * .05 : .52) + (noise(x / 9, y / 1.6) - .5) * .35 + speck(x, y) * .22);
    }
    for (int i = 0; i < 26; i++) {
        double x = hash(i, 401) * W, y = beach(x) + 2 + hash(i, 402) * 9;
        put(pic, x, y, ROCK, .7); put(pic, x + .5, y, ROCK, .25); put(pic, x, y + .5, SAND, .05);
    }
    box(pic, 116, 152, 176.5, 177.5, SAND, 0); box(pic, 88, 106, 173.5, 174.5, SAND, 0);
    driftwood(pic, 116, 177, 36, 4, -.05, STONE);
    driftwood(pic, 134, 173, 12, 2, -.4, STONE); driftwood(pic, 88, 174, 18, 2.5, .03, STONE);

    // the dune we stand on
    for (double x = 0; x < W; x += .5) {
        double edge = PIC_H - 15 * (1 - smooth(x / 80)) - 9 * smooth((x - 170) / 60) - 1.5 + noise(x / 2, 90);
        for (double y = half(edge); y < PIC_H; y += .5) put(pic, x, y, FRONT, 0);
        if (x < 74 || x > 168) for (int n = 0; n < 2; n++) if (speck(x, 20 + n) > -.05) { // beach grass, bent by the wind
            double lean = .5 + speck(x, 40 + n) * .7, len = 3 + hash((int)(x * 2), 30 + n) * 8;
            for (double i = 0; i < len; i += .5) put(pic, x + lean * i * i / len, edge - i, FRONT, 0);
        }
    }
    fir(pic, 9, 172, 50, FRONT, 0); fir(pic, 20, 174, 25, FRONT, 0); fir(pic, 224, 176, 30, FRONT, 0);
    driftwood(pic, 30, 173, 40, 3.5, .09, FRONT); driftwood(pic, 52, 172, 11, 1.5, -.55, FRONT);
}

// The open sea: swell rolling in, surf around the rocks, breakers, and a thin sheet of water running up the sand.
static void draw_sea(Frame *f) {
    const Picture *pic = &f->art->picture;
    const Palette *pal = &f->art->palette;
    const Mood *m = &f->mood;
    float push[COLS], swell[COLS], glit[COLS], fine[COLS], wash[COLS], line[4][COLS], thick[4], first[4], last[4];
    gboolean shiny = m->cover < .9 && (f->light[0] < STORM || f->light[1] < STORM);
    double wild = m->storm + m->rain * .35, up = .5 + .5 * sin(f->clock * .55);
    static float sand[COLS];
    if (!sand[0]) for (int x = 0; x < COLS; x++) sand[x] = beach(x / 2.0);
    noise_row(push, 0, COLS, f->clock * .1, 1 / 30.0, f->clock * .12);
    for (int x = 0; x < COLS; x++) wash[x] = sand[x] + (push[x] - .35f) * 5 + up * 3.2 + wild * 1.5;
    for (int i = 0; i < 4; i++) { // breakers form out there, grow, and run onto the beach
        double at = f->clock * .055 + i / 4.0, p = at - floor(at);
        noise_row(push, 0, COLS, i * 31 + floor(at) * 17, 1 / 70.0, 5);
        thick[i] = (.4 + p * 1.7) * smooth(p * 5) * (1 + wild * .5);
        first[i] = 999; last[i] = 0;
        for (int x = 0; x < COLS; x++)
            line[i][x] = 140 + (sand[x] - 140) * (p * .75 + p * p * .25) + (push[x] - .5f) * (2 + 3.5 * p);
        for (int x = 0; x < COLS; x++) { first[i] = MIN(first[i], line[i][x]); last[i] = MAX(last[i], line[i][x]); }
        first[i] -= thick[i] * 3.2f; last[i] += 1.1f; // rows it can touch
    }
    guint32 foams[2], films[2];
    for (int i = 0; i < 2; i++) {
        gboolean night = f->light[i] == NIGHT;
        foams[i] = blend(pal->paints[f->light[i]].lake[1], night ? 0x9db4d0 : 0xffffff, night ? .55 : .72);
        films[i] = night ? 0x9db4d0 : 0xffffff;
    }
    float ebb[COLS], reach_x = f->light[0] == NIGHT ? f->moon.x : f->sun.x, reach_y = f->light[1] == NIGHT ? f->moon.x : f->sun.x;
    for (int x = 0; x < COLS; x++) ebb[x] = .1f * sinf(f->clock * .9 + x * .02);
    for (int y = SEA * 2; y < PIC_ROWS; y++) {
        double uy = y / 2.0, d = uy - SEA, far = 90 / (d + 7);
        float reach = 5 + d * .75f;
        int g0 = 0, g1 = COLS, near[4], n = 0; // where the light glitters; which breakers are here
        if (shiny) {
            g0 = CLAMP((MIN(reach_x, reach_y) - reach * 2.4f) * 2 - 2, 0, COLS);
            g1 = CLAMP((MAX(reach_x, reach_y) + reach * 2.4f) * 2 + 3, g0, COLS);
        }
        for (int k = 0; k < 4; k++) if (uy >= first[k] && uy <= last[k]) near[n++] = k;
        f->touched[y] = TRUE;
        noise_row(swell, 0, COLS, f->clock * .12, 1 / (9 + d * 2.2), far * 3.2 + f->clock * (.55 + wild * .5));
        noise_row(push, 0, COLS, -f->clock * .2, 1 / (7 + d * .5), uy / 1.2 - f->clock * .6);
        if (shiny) {
            noise_row(glit, g0, g1, -f->clock * .25, 1 / 14.0, uy / .8 + f->clock * .5);
            noise_row(fine, g0, g1, 0, .2, uy / .6 - f->clock * .6);
        }
        for (int x = 0; x < COLS; x++) {
            int what = pic->material[y][x], i = f->pick[y & 3][x & 3], s = f->light[i];
            float grain = f->grain[y & 3][x & 3];
            const Paints *paint = &pal->paints[s];
            guint32 p;
            if (what == LAKE) {
                int from = x + (int)((push[x] - .5f) * (2 + d * .16f) + 64.5f) - 64;
                from = CLAMP(from, 0, COLS - 1);
                p = f->art->pixels[s][y][pic->material[y][from] == LAKE ? from : x];
                float crest = (swell[x] - .56f) * 5 + (push[x] - .5f) * 1.2f; // faces catch the sky, backs are dark
                if (crest > grain) p = blend(p, paint->lake[1], .5);
                else if (crest < grain - 2.6f) p = blend(p, paint->lake[0], .55);
                if (shiny && s < STORM && x >= g0 && x < g1) { // sun or moon on the water
                    float away = (x / 2.0f - (i ? reach_y : reach_x)) / reach;
                    if (fabsf(away) < 2.4f) {
                        float shine = expf(-away * away) * 1.02f - (glit[x] * .65f + fine[x] * .35f) * .98f;
                        if (shine > .42f) p = paint->glint;
                        else if (shine > .28f) p = blend(p, paint->glint, .6);
                        else if (shine > .13f) p = blend(p, paint->glint, .28);
                    }
                }
                guint32 foam = foams[i];
                if (surf[y][x] && (push[x] + swell[x]) * .5f + wild * .1f > .4f + surf[y][x] * .035f - ebb[x])
                    p = blend(p, foam, .85);
                if (wild > .2 && d > 3 && swell[x] > .8f - wild * .06f && push[x] > .55f) p = blend(p, foam, .6); // whitecaps
                for (int q = 0; q < n; q++) {
                    int k = near[q];
                    float over = line[k][x] - uy; // positive behind the breaking edge
                    if (over >= 0 && over < thick[k]) { if (push[x] * .6f + swell[x] * .4f > .34f) p = foam; }
                    else if (over >= 0 && over < thick[k] * 3.2f) { if (push[x] > .52f + over * .03f) p = blend(p, foam, .5); }
                    else if (over < 0 && over > -1.1f && thick[k] > 1) p = blend(p, paint->lake[0], .5); // shadow under the lip
                }
            } else if (what == SAND && uy < wash[x]) {
                float over = wash[x] - uy;
                p = over < .8f ? blend(f->art->pixels[s][y][x], films[i], .7)
                    : blend(f->art->pixels[s][y][x], paint->lake[1], over < 1.5f || push[x] > .62f ? .7 : .45);
            } else continue;
            frame_water(f, x, y, i, p);
        }
    }
}

// The lighthouse turns: a beam to one side, a flash as it passes us, a beam to the other.
static void draw_beam(Frame *f) {
    const Picture *pic = &f->art->picture;
    double lamp_on = after_dark(f) ? 1 : MAX(f->mood.fog, f->mood.storm) * .7;
    if (lamp_on <= 0) return;
    double turn = f->clock * .55, side = cos(turn), flash = pow(MAX(0, sin(turn)), 24), len = 210 * fabs(side) * lamp_on;
    for (int j = 0; j < len; j++) {
        int x = 393 + (side > 0 ? 1 : -1) * (j + 5);
        double wide = 1.5 + j * .055, a = .34 * lamp_on * (1 - j / len);
        for (int k = -wide; k <= wide; k++)
            if (open_sky(pic, x, 173 + k) && a * (1.35 - abs(k) / wide) > bayer(x, 173 + k) * .42)
                fleck(f, x, 173 + k, 0xffeeb8, .3);
    }
    double r = 6 + 13 * flash;
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        double q = 1 - hypot(i, j) / r;
        if (q > 0 && q * (.55 + flash) > bayer(393 + i, 173 + j)) fleck(f, 393 + i, 173 + j, 0xfff3c4, .35 + .5 * flash * q);
    }
}

// Basalt, whitewash and red paint, everything a little greyer than at the castle.
static void tint(Palette *pal) {
    for (int i = 0; i < LIGHTS; i++) {
        Paints *p = &pal->paints[i];
        for (int k = 0; k < 3; k++) {
            guint32 stone = p->stone[k];
            p->stone[k] = blend(grey(stone, .5), 0xffffff, i == NIGHT || i == STORM ? .06 : .12 * k);
            p->roof[k] = times(blend(stone, 0xffffff, .15), k ? 0xd8604c : 0xb06058);
            p->rock[k] = blend(grey(p->rock[k], .55), p->lake[0], .22);
            p->wood[k] = grey(p->wood[k], .15); p->grass[k] = grey(p->grass[k], .15); p->far[k] = grey(p->far[k], .2);
        }
        for (int k = 0; k < 2; k++) {
            p->lake[k] = grey(p->lake[k], .22); pal->colors[i].cloud[k] = grey(pal->colors[i].cloud[k], .15);
        }
        for (int k = 0; k < 8; k++) pal->colors[i].sky[k] = grey(pal->colors[i].sky[k], .2);
        pal->colors[i].ink[0] = grey(pal->colors[i].ink[0], .2);
    }
}

static Point sun(double k) { return (Point){ 28 + 92 * sin(k * G_PI / 2), 119 - 84 * sin(k * G_PI) }; }

const Scene coast = {
    .name = "coast",
    .horizon = SEA, .shore = SEA, .mist_row = 126, .fog_row = 134,
    .rings_top = 131, .rings_depth = 31,
    .mirror = MIRROR_SEA, .metal_glow = .03,
    .build = build, .sun = sun, .moon = moon_overhead,
    .tint = tint, .water = draw_sea, .animate_over = draw_beam,
};
