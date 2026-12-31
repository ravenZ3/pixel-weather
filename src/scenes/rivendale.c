#include "art/brushes.h"
#include "render/frame.h"
#include "scenes/scene.h"

// ---------- drawing Rivendale ----------
#define POOL 165 // where the banks meet the pool

// x, y, width of each waterfall's foot
static const double landings[][3] = { { 71, 171, 9 }, { 117, 164, 7 }, { 133, 165, 8 }, { 149, 164, 7 }, { 193, 171, 8 } };

// a waterfall, wider and further along at the foot
static void cascade(Picture *pic, double x0, double x1, double top, double foot, double flare, double drift) {
    for (double y = top; y < foot; y += .5) {
        double k = (y - top) / (foot - top), a = x0 - flare * k + drift * k * k + (noise(y / 3, x0) - .5) * 1.4,
            b = x1 + flare * k + drift * k * k + (noise(y / 3, x1 + 7) - .5) * 1.4;
        for (double x = half(a); x < b; x += .5) {
            double u = (x - a) / (b - a), side = MIN(u, 1 - u);
            put(pic, x, y, FALL, y < top + 1 ? 1 : (side < .12 ? .3 : .62) + (noise(x / 1.6, x0) - .5) * .35 + k * .12);
        }
    }
}

static void lancets(Picture *pic, double x0, double x1, double y0, double h, double step) {
    for (double x = x0; x < x1; x += step) { window(pic, x, y0, 1, h); put(pic, x - .5, y0, STONE, .95); }
}

// A long hall seen from its corner: slate roof, a row of windows, and a gable with a pale frame at one end.
static void hall(Picture *pic, double x0, double c, double r, double ridge, double eaves, double base, int lights) {
    for (double y = ridge; y < eaves; y += .5) {
        double k = (y - ridge) / (eaves - ridge), a = half(x0 + 7 * (1 - k)), b = c + r * k;
        for (double x = a; x < b; x += .5) if (y < ridge + 1) put(pic, x, y, STONE, y == ridge ? 1 : .35);
        else if (x < a + 1.5) put(pic, x, y, STONE, x < a + 1 ? 1 : .25);
        else shingles(pic, x, y, ridge, .82 - k * .32 + (noise(x / 5, y / 3) - .5) * .2);
    }
    wall(pic, x0 + 1.5, c, eaves, base, .56);
    EACH(x0 + 1.5, c, eaves, eaves + 1.5) put(pic, x, y, y < eaves + .5 ? ROOF : STONE, .08);
    for (double x = x0 + 1.5; x < c - r; x += 5) {
        box(pic, x, x + .5, eaves + 1.5, base, STONE, .95); box(pic, x + .5, x + 1, eaves + 1.5, base, STONE, .2);
    }
    if (lights) lancets(pic, x0 + 4, c - r - 1, eaves + 3, MIN(base - eaves - 5, 5), 2.5);
    double tip = ridge - 2;
    gable(pic, c, r, tip, eaves + 1, base);
    for (double y = tip + 1; y < eaves + 1.5; y += .5) { // the frame overhangs, with a shadow under it
        double w = .8 + (r + 1.4) * (y - tip) / (eaves + 1 - tip);
        for (int side = -1; side <= 1; side += 2)
            for (double i = 0; i < 2.5; i += .5)
                put(pic, c + .5 + side * (w - i) - (side > 0 ? .5 : 0), y, STONE, i < 1 ? (side < 0 ? 1 : .8) : i < 1.5 ? .5
                    : .1);
    }
    double mid = tip + (eaves - tip) * .5;
    window(pic, c - .5, mid - 1, 2, 3.5); // three small lights under the point
    if (r > 6) { window(pic, c - 3, mid + 1, 1, 2.5); window(pic, c + 3, mid + 1, 1, 2.5); }
    box(pic, c - r + 1, c + r, eaves + 1, eaves + 1.5, STONE, 1); box(pic, c - r + 1, c + r, eaves + 1.5, eaves + 2, STONE, .15);
    if (base - eaves > 6)
        for (double x = c - r + 2; x < c + r - 1.5; x += 3) window(pic, x, eaves + 3, 2, MIN(base - eaves - 4.5, 7));
}

static void belfry(Picture *pic, double c, double r, double tip, double eaves, double base) { // slim tower with an open lantern
    drum(pic, c - r + .5, c + r, eaves + 9, base);
    drum(pic, c - r - .5, c + r + 1, eaves + 1, eaves + 9);
    for (int i = -1; i <= 1; i++) window(pic, half(c + i * r * .72), eaves + 2.5, i ? .5 : 1, 4.5);
    ring(pic, c - r - 1, c + r + 1.5, eaves + 8); ring(pic, c - r - 1, c + r + 1.5, eaves + 1);
    ring(pic, c - r, c + r + .5, eaves + 17);
    spire(pic, c + .5, r + 1.2, tip, eaves);
    window(pic, c, eaves + 12, 1, 3);
}

static double bank_top(double x) {
    static const double west[][2] = { { -1, 118 }, { 14, 126 }, { 36, 136 }, { 62, 139 }, { 98, 137 }, { 105, 142 }, { 110, 152 },
        { 114, 167 } };
    static const double east[][2] = { { 151, 167 }, { 156, 152 }, { 161, 141 }, { 166, 136 }, { 200, 135 }, { 216, 130 },
        { 231, 122 } };
    return x < 114 ? along(west, G_N_ELEMENTS(west), x) : x < 151 ? 999 : along(east, G_N_ELEMENTS(east), x);
}

static void build(Picture *pic) {
    // from the far end of the valley toward us
    static const double end[][2] = { { 100, 112 }, { 128, 106 }, { 140, 103 }, { 152, 98 }, { 166, 91 }, { 180, 96 },
        { 231, 88 } };
    static const double right[][2] = { { 143, 126 }, { 158, 108 }, { 172, 98 }, { 186, 87 }, { 198, 92 }, { 208, 80 },
        { 220, 71 }, { 231, 68 } };
    static const double middle[][2] = { { 60, 84 }, { 78, 80 }, { 90, 75 }, { 102, 79 }, { 112, 92 }, { 121, 95 }, { 130, 105 },
        { 138, 119 }, { 146, 130 } };
    static const double left[][2] = { { 14, 74 }, { 26, 62 }, { 38, 56 }, { 50, 52 }, { 60, 60 }, { 68, 74 }, { 77, 84 },
        { 86, 104 }, { 94, 118 } };
    static const double near[][2] = { { -1, 56 }, { 8, 60 }, { 18, 66 }, { 26, 76 }, { 32, 92 }, { 40, 112 } };
    for (double x = 0; x < W; x += .5) for (double y = 112; y < 146; y += .5) put(pic, x, y, FAR, .8 - (y - 112) * .01);
    mountain(pic, end, G_N_ELEMENTS(end), 11, .95, 0);
    mountain(pic, right, G_N_ELEMENTS(right), 23, .42, .42);
    mountain(pic, middle, G_N_ELEMENTS(middle), 37, .3, .38);
    mountain(pic, left, G_N_ELEMENTS(left), 53, .16, .3);
    mountain(pic, near, G_N_ELEMENTS(near), 71, .08, .3);
    for (double x = 0; x < 24; x += 1.6)
        fir(pic, half(x), along(near, G_N_ELEMENTS(near), x) + 3, 5 + hash(x * 2, 81) * 6, HILL, .3 + hash(x * 2, 82) * .3);
    cascade(pic, 20.5, 23, 71, 104, 1.8, 3);
    for (int i = 0; i < 7; i++) fir(pic, 2 + i * 4.2, 112 + hash(i, 91) * 6, 17 + hash(i, 92) * 11, HILL, .22 + hash(i, 93) * .3);
    for (int i = 0; i < 7; i++)
        fir(pic, 204 + i * 4.4, 119 - i * .8 + hash(i, 94) * 4, 15 + hash(i, 95) * 12, HILL, .22 + hash(i, 96) * .3);

    // the river above the falls, and the pool below
    box(pic, 100, 164, 133, 147, LAKE, 0);
    box(pic, 0, W, POOL, PIC_H, LAKE, 0);
    cascade(pic, 109, 157, 146, POOL + .5, 0, 0);

    // the banks: dark rock that the boulders sit on
    for (double x = 0; x < W; x += .5) for (double y = half(bank_top(x) + (noise(x / 2, 61) - .5) * 2);
        y < POOL + 1 + noise(x / 3, 62) * 2; y += .5) {
        double t = .2 + (noise(x / 2.5, y / 5) - .5) * .5, moss = noise(x / 6, y / 5 + 60);
        put(pic, x, y, moss > .5 ? GRASS : ROCK, moss > .5 ? .25 + (noise(x / 1.2, y) - .5) * .6 : t);
    }

    // bridge: three round arches on piers that stand in the river
    static const double arches[] = { 117, 133, 149 };
    for (double x = 101; x < 165; x += .5) {
        double hump = 128.5 + pow((x - 133) / 32, 2) * 2;
        for (double y = half(hump); y < 158; y += .5) {
            double d = 99, side = 0;
            for (int i = 0; i < 3; i++) {
                double q = y < 141 ? hypot(x + .25 - arches[i], y - 141) : fabs(x + .25 - arches[i]);
                if (q < d) {
                    d = q; side = x - arches[i];
                }
            }
            if (d < 6.3) continue;
            double deep = y - hump, t = deep < .5 ? 1 : deep < 1 ? .8 : deep < 1.5 ? .25 : deep < 3 ? .72 + masonry(x, y)
                : deep < 3.5 ? .12 : .56 + masonry(x, y);
            if (d < 7.6 && deep > 3.5) t = side > 0 ? .95 : y < 141 ? .7 : .4; // ring of cut stone; the light comes from the left
            if (d < 6.8) t = side < 0 ? .1 : .7;
            if (y > 141) t -= (y - 141) * .02;
            put(pic, x, y, y > 146 + noise(x / 2, 7) * 2 ? ROCK : STONE, t);
        }
    }
    for (int i = 0; i < 2; i++) {
        boulder(pic, 125 + i * 16, 156, 3.4, 7, 700 + i); boulder(pic, 123.5 + i * 18, 162, 2.6, 4, 704 + i);
    }

    // left: the great hall with its tower, two houses in front
    tree(pic, 107, 119, 8, 8.5, 210, LEAF);
    hall(pic, 84, 97, 5, 107, 114, 126, 0);
    hall(pic, 17, 78, 9, 96, 109, 128, 1);
    gable(pic, 57, 5, 99, 108, 112); window(pic, 56, 102.5, 1, 4); window(pic, 58, 102.5, 1, 4); // dormer
    belfry(pic, 40.5, 4, 65, 75, 118);
    for (double y = 104; y < 118; y += .5) {
        double w = 5 * sqrt(MAX(0, 1 - pow((y - 109) / 5, 2) * (y < 109)));
        for (double x = 41 - w; x < 41 + w; x += .5)
            put(pic, half(x), y, STONE, w > 4.5 && x < 37 ? 1 : .72 - (x - 36) * .05 + masonry(x, y));
    }
    window(pic, 40, 107, 2, 8);
    box(pic, 58, 66, 124, 142, STONE, .12);
    tree(pic, 107, 129, 4.5, 4, 212, LEAF); tree(pic, 159, 129, 4, 4, 222, LEAF);
    hall(pic, 15, 51, 8.5, 111, 124, 141, 1);
    hall(pic, 62, 95, 8, 115, 127, 142, 0);
    lancets(pic, 65, 86, 130, 6, 2.5);
    box(pic, 63.5, 87, 137.5, 138, STONE, .95); box(pic, 63.5, 87, 138, 138.5, STONE, .15);

    // right: a hall with a cross gable and a slim tower
    tree(pic, 158, 119, 6.5, 8, 220, LEAF);
    belfry(pic, 196.5, 3.2, 79, 89, 114);
    hall(pic, 174, 214, 7, 111, 122, 136, 1);
    for (double y = 109; y < 122; y += .5)
        for (double x = half(166 + (y - 109) * .55); x < 209 - (y - 109) * .2; x += .5)
            if (y < 110) put(pic, x, y, STONE, y == 109 ? 1 : .35);
    else if (mat_at(pic, x, y) != STONE || x < 190) shingles(pic, x, y, 109, .86 - (y - 109) * .03);
    gable(pic, 167, 7, 107, 122, 137);
    for (double y = 108; y < 123; y += .5) {
        double w = .8 + 8.2 * (y - 107) / 15;
        for (int side = -1; side <= 1; side += 2)
            for (double i = 0; i < 2; i += .5) put(pic, 167.5 + side * (w - i), y, STONE, i < 1 ? 1 : i < 1.5 ? .5 : .1);
    }
    window(pic, 166.5, 112, 2, 4); window(pic, 164, 115, 1, 2.5); window(pic, 170, 115, 1, 2.5);
    for (double x = 162.5; x < 173; x += 3) window(pic, x, 124.5, 2, 9);
    gable(pic, 190, 5, 114, 124, 137);
    window(pic, 189, 118, 2, 3.5); window(pic, 187, 127, 1.5, 6); window(pic, 190, 127, 1.5, 6); window(pic, 193, 127, 1, 6);
    EACH(160, 215, 135.5, 139) put(pic, x, y, STONE, y < 136 ? 1 : y < 136.5 ? .2 : .45 + masonry(x, y));

    // boulders down to the water, then the two side falls
    static const double rocks[][4] = { { 106, 150, 6, 8 }, { 109, 160, 6, 7 }, { 97, 148, 6, 7 }, { 99, 160, 7, 7 },
        { 88, 152, 7, 8 }, { 89, 163, 7, 5 }, { 79, 151, 6, 7 }, { 81, 163, 5, 5 },
        { 52, 148, 7, 6 }, { 44, 155, 7, 7 }, { 53, 161, 6, 7 }, { 60, 144, 5, 4 }, { 34, 151, 7, 6 }, { 36, 163, 8, 6 },
            { 47, 169, 8, 5 },
        { 161, 149, 5, 8 }, { 156, 160, 6, 7 }, { 170, 150, 6, 9 }, { 167, 162, 7, 6 }, { 180, 149, 6, 8 }, { 178, 163, 6, 6 },
            { 206, 147, 8, 8 }, { 203, 160, 5, 8 }, { 214, 156, 9, 9 }, { 209, 169, 8, 5 }, { 222, 144, 8, 8 } };
    for (guint i = 0; i < G_N_ELEMENTS(rocks); i++) boulder(pic, rocks[i][0], rocks[i][1], rocks[i][2], rocks[i][3], 720 + i);
    cascade(pic, 58, 66, 148, 171, 1, 9);
    cascade(pic, 191, 200, 143, 171, .8, -3);
    boulder(pic, 56, 152, 4, 5, 760);
    boulder(pic, 203, 148, 4, 5, 761);
    boulder(pic, 82, 169, 4, 2.6, 762); boulder(pic, 181, 169, 4, 2.6, 763); boulder(pic, 188, 147, 3, 5, 764);

    // round trees and bushes
    static const double bushes[][4] = { { 6, 118, 11, 13 }, { 4, 138, 12, 12 }, { 19, 140, 9, 9 }, { 32, 146, 7, 6 },
        { 45, 144, 7, 5.5 }, { 58, 142, 4.5, 4 }, { 74, 147, 6, 5.5 }, { 95, 145, 6, 6.5 }, { 104, 141, 4, 5 },
        { 86, 145, 4, 3 }, { 29, 158, 8, 5 }, { 164, 142, 6, 5 }, { 174, 140, 5, 4 }, { 185, 141, 6, 4 }, { 207, 137, 7, 6 },
            { 221, 126, 12, 14 }, { 226, 145, 9, 10 }, { 171, 164, 4, 3 } };
    for (guint i = 0; i < G_N_ELEMENTS(bushes); i++)
        tree(pic, bushes[i][0], bushes[i][1], bushes[i][2], bushes[i][3], 230 + i * 3, LEAF);

    // our side: grassy corners, then dark firs
    for (double x = 0; x < W; x += .5) {
        double edge = 184 - 22 * smooth((78 - x) / 66) - 20 * smooth((x - 162) / 60) + (noise(x / 5, 95) - .5) * 3,
            dark = edge + 5 + noise(x / 4, 96) * 5;
        for (double y = half(edge); y < PIC_H; y += .5) {
            double t = .62 - (y - edge) * .07 + (noise(x / 1.4, y / .9) - .5) * .8;
            put(pic, x, y, y > dark ? FRONT : LEAF, t);
        }
    }
    static const double firs[][3] = { { 9, 178, 53 }, { 27, 178, 34 }, { 40, 180, 15 }, { 222, 178, 46 }, { 206, 179, 30 },
        { 194, 181, 13 } };
    for (guint i = 0; i < G_N_ELEMENTS(firs); i++) fir(pic, firs[i][0], firs[i][1], firs[i][2], FRONT, 0);
    for (double x = 0; x < W; x += .5)
        for (double y = half(179.5 - 3 * smooth((60 - x) / 60) - 3 * smooth((x - 175) / 55) + noise(x / 2, 97) * 1.5); y < PIC_H;
            y += .5)
            put(pic, x, y, FRONT, 0);
}

// Falling water: bright strands that slide down, each at its own pace, and spray where they land.
static void draw_falls(Frame *f) {
    const Picture *pic = &f->art->picture;
    const Palette *pal = &f->art->palette;
    static short span[PIC_ROWS][2];
    static gboolean measured;
    for (int y = 0; y < PIC_ROWS && !measured; y++) {
        span[y][0] = COLS;
        for (int x = 0; x < COLS; x++) if (pic->material[y][x] == FALL) { span[y][0] = MIN(span[y][0], x); span[y][1] = x + 1; }
    }
    measured = TRUE;
    double pour = f->clock * (5 + f->mood.rain * 2);
    for (int y = 0; y < PIC_ROWS; y++) {
        if (span[y][0] >= span[y][1]) continue;
        f->touched[y] = TRUE;
        float strand[COLS], clump[COLS];
        noise_row(strand, span[y][0], span[y][1], 0, 1 / 2.3, y / 26.0 - pour * .5);
        noise_row(clump, span[y][0], span[y][1], 40, 1 / 6.0, y / 11.0 - pour * .8);
        for (int x = span[y][0]; x < span[y][1]; x++) if (pic->material[y][x] == FALL) {
            int i = f->pick[y & 3][x & 3], s = f->light[i];
            float grain = f->grain[y & 3][x & 3], v = pic->brightness[y][x] + (strand[x] - .5f) * .95f + (clump[x] - .5f) * .55f;
            v = CLAMP((int)(v * 6 + grain * .8f) / 6.0f, 0, 1);
            const Paints *p = &pal->paints[s];
            guint32 low = blend(p->lake[0], p->lake[1], .55), mid = blend(p->lake[1], foam_color(s), .3), high = blend(p->lake[1],
                foam_color(s), .85);
            frame_water(f, x, y, i, v < .5f ? blend(low, mid, v * 2) : blend(mid, high, v * 2 - 1));
        }
    }
}

// drawn last, over water and rock
static void draw_spray(Frame *f) {
    for (guint k = 0; k < G_N_ELEMENTS(landings); k++) {
        const double *at = landings[k];
        for (int i = 0; i < at[2] * 5; i++) {
            double p = hash(i, k + 500) + f->clock * (.35 + hash(i, k + 510) * .3), q = fmod(p, 1);
            double x = at[0] + (hash(i, (int)p + k * 31) - .5) * at[2] * 2.3,
                y = at[1] + 1.5 - q * (2 + hash(i, k + 520) * 5) + (hash(i, 530) - .5) * 2, r = 1 + 2.4 * q;
            guint32 c = foam_color(f->light[0]);
            if (f->dim[0]) c = dim(c);
            for (int v = -r; v <= r; v++)
                for (int u = -r; u <= r; u++)
                    if (hypot(u, v) <= r && (1 - q) > bayer(x * 2 + u, y * 2 + v)) fleck(f, x * 2 + u, y * 2 + v, c, .5);
        }
    }
}

static void animate(Frame *f) { draw_falls(f); draw_spray(f); }

static void tint(Palette *p) { // slate gone a little green
    for (int i = 0; i < LIGHTS; i++) if (i != NIGHT && i != SNOW)
        for (int k = 0; k < 3; k++) p->paints[i].roof[k] = blend(p->paints[i].roof[k], p->leaves[i][k], .22);
}

// They rise and set in the gap between the mountains.
static Point sun(double k) { return (Point){ 126 + 20 * k - 46 * sin(k * G_PI), 97 - 61 * sin(k * G_PI) }; }
static Point moon(double k) { Point p = moon_overhead(k); return (Point){ p.x + 32, p.y - 14 }; }

const Scene rivendale = {
    .name = "rivendale", .old_name = "valley",
    .horizon = 133, .shore = POOL, .mist_row = 139, .fog_row = 134,
    .rings_top = 167, .rings_depth = 13,
    .mirror = MIRROR_LAKE, .metal_glow = .03,
    .build = build, .sun = sun, .moon = moon,
    .tint = tint, .animate = animate,
};
