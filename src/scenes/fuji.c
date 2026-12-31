#include "art/brushes.h"
#include "render/frame.h"
#include "scenes/scene.h"

// ---------- drawing Mount Fuji ----------
#define BAY 139 // the far shore of the lake

static void eave(Picture *pic, double c, double w, double y0, double h) { // a tiled roof that sweeps up at the corners
    for (double x = half(c - w); x <= c + w; x += .5) {
        double u = fabs(x - c) / w, lift = 2.6 * pow(u, 4), top = y0 + (u < .3 ? 0 : h * pow((u - .3) / .7, .62)) - lift,
            foot = y0 + h + .8 - lift;
        for (double y = half(top); y < foot; y += .5)
            put(pic, x, y, ROOF, y < half(top) + .5 ? .95 - u * .2 : y >= foot - .5 ? .02 : y >= foot - 1 ? .6
                : (x < c ? .62 : .4) - (fmod(fabs(x - c), 2) < .5 ? .26 : 0));
        if (u < .93) { put(pic, x, foot, RED, fmod(fabs(x - c), 1.5) < .5 ? .5 : .05); put(pic, x, foot + .5, RED, .04); }
    }
}

static void storey(Picture *pic, double c, double w, double y0, double y1) { // red posts, pale panels, lit windows
    EACH(half(c - w), c + w, y0, y1) {
        double at = x - c + w, bay = fmod(at, w / 2.5), u = at / (2 * w);
        if (bay < 1 || y > y1 - 1 || y < y0 + 1) put(pic, x, y, RED, (bay < .5 ? .85 : .6) - u * .3);
        else if (bay > w / 2.5 - 2.6 && y > y0 + 1.5 && y < y1 - 1.5)
            put(pic, x, y, WINDOW, hash((int)(at / (w / 2.5)), (int)y0) * .8);
        else put(pic, x, y, RED, .34 - u * .15 + (noise(x, y) - .5) * .1);
    }
    // balcony rail
    for (double x = half(c - w - 1); x < c + w + 1; x += .5) {
        put(pic, x, y1 - 1.5, RED, 1 - .4 * (x > c)); put(pic, x, y1 - 1, RED, .12);
    }
}

static void build(Picture *pic) {
    // the mountain: concave slopes, a notched crater, snow that runs down the gullies
    for (double x = 0; x < W; x += .5) for (double y = 122; y < BAY; y += .5) put(pic, x, y, FAR, .6);
    for (double x = 20; x < 226; x += .5) {
        double d = fabs(x - 118), top = 77 + (d < 6 ? 1.2 * (noise(x / 1.5, 3) - .3) * 2
            : 49 * (1 - exp(-(d - 6) / 47)) * 1.12) + (noise(x / 2.5, 13) - .5) * MIN(d / 12, 2.2);
        for (double y = half(top); y < 130; y += .5) {
            double fall = (x - 118) / (y - 62), rib = noise(fall * 11 + 40, y / 40), fine = noise(fall * 34 + 90, y / 11),
                left = x < 118 - (y - 77) * .12 + (rib - .5) * 12;
            double t = (left ? .72 : .4) + (rib - .5) * .7 + (fine - .5) * .4;
            double line = 99 + (noise(fall * 9 + 7, 5) - .5) * 26 + (noise(fall * 26 + 7, 6) - .5) * 12 + d * .05;
            if (y < line) put(pic, x, y, CAP, t + .12);
            else put(pic, x, y, FAR, .1 + t * .42 + smooth((y - 108) / 22) * .3);
        }
    }
    // foothills and the trees on the far shore
    for (double x = 0; x < W; x += .5) {
        double hill = 121 - 7 * smooth((60 - x) / 60) - 8 * smooth((x - 150) / 70) + (noise(x / 16,
            31) - .5) * 5 + (noise(x / 1.5, 32) - .5) * 1.4;
        for (double y = half(hill); y < BAY; y += .5)
            put(pic, x, y, bayer(floor(x * 2), floor(y * 2)) < .42 - (y - hill) * .02 ? FAR
                : MEADOW, .3 + (noise(x / 5, y / 2) - .5) * .5);
    }
    for (int i = 0; i < 54; i++) {
        double x = i * 4.3 + hash(i, 41) * 3;
        tree(pic, x, 134 + hash(i, 42) * 2, 3.5 + hash(i, 43) * 2.5, 3 + hash(i, 44) * 1.6, 800 + i, MEADOW);
    }
    static const double pink[] = { 74, 81, 88, 105, 124, 131, 137, 143 };
    for (guint i = 0; i < G_N_ELEMENTS(pink); i++) tree(pic, pink[i], 135.5, 3.6, 2.6, 860 + i, BLOOM);
    for (double x = 0; x < W; x += .5) { put(pic, x, BAY - 1, LEAF, .1); put(pic, x, BAY - .5, ROCK, .05); }
    box(pic, 0, W, BAY, PIC_H, LAKE, 0);

    // the banks on both sides
    for (int i = 0; i < 5; i++) fir(pic, 2 + i * 5.5, 142, 19 + hash(i, 51) * 9, HILL, .2 + hash(i, 52) * .25);
    for (int i = 0; i < 5; i++) fir(pic, 209 + i * 5.2, 142, 22 + hash(i, 53) * 11, HILL, .2 + hash(i, 54) * .25);
    for (double x = 0; x < W; x += .5) {
        double l = 72 - x, r = x - 170, in = MAX(l, r);
        if (in < 0) continue;
        double top = 147 - 5.5 * smooth(in / 26) + (noise(x / 3, 55) - .5) * 1.5,
            foot = 148 + 4 * smooth(in / 22) + (noise(x / 2.5, 56) - .5) * 1.6;
        for (double y = half(top); y < foot; y += .5)
            put(pic, x, y, y > foot - 1.5 ? ROCK : GRASS, y > foot - 1.5 ? .15
                : .8 - (y - top) * .09 + (noise(x / 1.6, y / .8) - .5) * .6);
    }

    // a thatched hut and a small pine
    for (double y = 121; y < 134; y += .5) {
        double k = (y - 121) / 13, a = 32 - 10 * pow(k, 1.3), b = 45 + 10 * pow(k, 1.3);
        for (double x = half(a); x < b; x += .5)
            put(pic, x, y, SAND, y < 122 ? .1 : y > 132.5 ? .05 : (x < 38 + k * 2 ? .62 : .4) + (noise(x / .8, y / 4) - .5) * .5);
    }
    EACH(25, 52, 134, 145) {
        double post = fmod(x - 25, 6.5);
        put(pic, x, y, post < 1 || y < 135 || y > 143.5 ? SAND : post > 2 && post < 5.5 && y > 136 && y < 141.5 ? WINDOW
            : SAND, post < 1 ? .55 : post > 2 && post < 5.5 && y > 136 && y < 141.5 ? (fmod(post, 1.5) < .5 ? .75 : .3)
            : y < 135 ? .02 : .24);
    }
    limb(pic, 61, 146, 60, 121, 2, 1, 0); limb(pic, 60, 134, 68, 129, 1.2, .6, 0); limb(pic, 60, 131, 53, 127, 1.2, .6, 0);
    tree(pic, 60, 119, 7.5, 3, 900, GRASS); tree(pic, 68, 127, 5.5, 2.3, 901, GRASS); tree(pic, 53, 125.5, 5, 2.2, 902, GRASS);

    // pagoda, from the bottom roof up so that each one overlaps the storey below
    tree(pic, 178, 139, 7.5, 6.5, 910, BLOOM); tree(pic, 222, 134, 11, 10, 911, BLOOM);
    EACH(184, 213, 142, 147) put(pic, x, y, STONE, y < 142.5 ? 1 : y < 143 ? .3 : .6 - (x - 184) * .01 + masonry(x, y));
    for (int i = 3; i >= 0; i--) {
        double y0 = 94 + i * 12, w = 15.5 + i * 1.3;
        storey(pic, 198.5, 9 + i * .8, y0 + 5.5, i == 3 ? 142.5 : y0 + 13);
        eave(pic, 198.5, w, y0, 6);
    }
    for (double y = 73; y < 95; y += .5) {
        double w = y < 76 ? .5 : fmod(y, 2) < 1 && y < 91 ? 1.2 + (y - 76) * .06 : y > 91 ? 2 : .5;
        for (double x = half(198.5 - w); x < 198.5 + w; x += .5) put(pic, x, y, ROOF, x < 198.5 ? .7 : .15);
    }

    // the gate in the water
    for (int side = -1; side <= 1; side += 2) {
        double c = 158.5 + side * 9;
        for (int k = -1; k <= 1; k += 2)
            box(pic, half(c + k * 4.5 - .75), half(c + k * 4.5 + .75), 139, 152, RED, k < 0 ? .5 : .22);
        for (double x = c - 6; x < c + 6; x += .5) for (int j = 0; j < 2; j++) {
            put(pic, x, 141 + j * 5, RED, .8); put(pic, x, 141.5 + j * 5, RED, .2);
        }
        for (double y = 124; y < 153; y += .5)
            for (double i = -1.5; i < 1.5; i += .5)
                put(pic, c + i + side * (y - 124) * .03, y, RED, i < -.5 ? .95 : i < .5 ? .55 : .15);
    }
    EACH(145.5, 172, 130, 132) put(pic, x, y, RED, y < 130.5 ? .95 : y < 131.5 ? .5 : .06);
    box(pic, 157.5, 160, 126, 130, RED, .3);
    for (double x = 141.5; x < 176; x += .5) {
        double lift = 3 * pow(fabs(x - 158.5) / 17, 3);
        for (double y = 0; y < 4; y += .5)
            put(pic, x, 122.5 - lift + y, y < 1.5 ? ROOF : RED, y < .5 ? .7 : y < 1.5 ? .15 : y < 2 ? 1 : y < 3 ? .5 : .06);
    }

    // the old pine on our left
    limb(pic, 13, 149, 18, 112, 5.5, 4, 0); limb(pic, 18, 114, 27, 76, 4, 1.8, 0);
    limb(pic, 22, 100, 46, 97, 2.2, 1, -2);
    limb(pic, 20, 106, 3, 96, 2, 1, 0);
    limb(pic, 25, 86, 44, 80, 1.8, .8, 0); limb(pic, 24, 90, 9, 83, 1.8, .8, 0); limb(pic, 18, 114, 34, 112, 1.6, .7, 0);
    tree(pic, 27, 70, 17, 6.5, 920, GRASS);
    tree(pic, 44, 78, 11, 4.4, 921, GRASS);
    tree(pic, 9, 81, 12, 5, 922, GRASS);
    tree(pic, 46, 95, 14, 5, 923, GRASS); tree(pic, 4, 94, 10, 5, 924, GRASS); tree(pic, 35, 110, 8, 3.4, 925, GRASS);
    for (int i = 0; i < 40; i++) { double x = i * 1.6; tree(pic, x, 150 + hash(i, 57) * 1.5, 2, 1.3, 940 + i, GRASS); }

    // blossom close by, and the edge we stand on
    for (double x = 0; x < W; x += .5)
        for (double y = half(180 - 12 * smooth((44 - x) / 44) - 2 * smooth((x - 200) / 30) + noise(x / 2, 97)); y < PIC_H;
            y += .5)
            put(pic, x, y, FRONT, 0);
    limb(pic, -2, 176, 34, 163, 2.2, .8, -2);
    limb(pic, 6, 172, 24, 154, 1.6, .7, 0); limb(pic, 20, 171, 52, 173, 1.6, .7, 0); limb(pic, -1, 164, 12, 152, 1.6, .7, 0);
    static const double sprays[][3] = { { 3, 156, 7 }, { 13, 153, 5.5 }, { 24, 154, 4.5 }, { 8, 166, 9 }, { 20, 163, 6 },
        { 32, 162, 5.5 }, { 27, 171, 7 }, { 41, 172, 6.5 }, { 52, 173, 5 }, { 60, 176, 3.5 }, { 13, 176, 9 }, { 36, 179, 7 } };
    for (guint i = 0; i < G_N_ELEMENTS(sprays); i++)
        tree(pic, sprays[i][0], sprays[i][1], sprays[i][2], sprays[i][2] * .72, 960 + i, BLOOM);
    // loose petals
    for (int i = 0; i < 90; i++) {
        double a = hash(i, 71), x = a * 66, y = 183 - 34 * (1 - a) * hash(i, 72) - 6;
        if (mat_at(pic, x, y) == LAKE) {
            put(pic, x, y, BLOOM, .8); if (i % 2) put(pic, x + .5, y, BLOOM, .5);
        }
    }
}

// blown off the trees, only low over the lake
static void draw_petals(Frame *f) {
    const Palette *pal = &f->art->palette;
    double wet = MAX(f->mood.rain, f->mood.snow);
    for (int i = 0; i < 16 * (1 - wet); i++) {
        double p = hash(i, 601) + f->clock * (.045 + hash(i, 602) * .04), q = fmod(p, 1);
        int x = (hash(i, (int)p + 603) * 150 - 20 + q * 80 + sin(f->clock * 1.3 + i) * 3) * 2,
            y = (118 + q * 62 + sin(f->clock * 1.9 + i * 2) * 1.5) * 2;
        guint32 c = pal->blooms[f->light[0]][2];
        if (f->dim[0]) c = dim(c);
        fleck(f, x, y, c, .9); fleck(f, x + 1, y, c, .7); if (sin(f->clock * 3 + i) > 0) fleck(f, x, y + 1, c, .6);
    }
}

static Point sun(double k) { return (Point){ 66 + 94 * k - 22 * sin(k * G_PI), 101 - 63 * sin(k * G_PI) }; }
static Point moon(double k) { Point p = moon_overhead(k); return (Point){ p.x + 14, p.y }; }

const Scene fuji = {
    .name = "fuji",
    .horizon = BAY, .shore = BAY, .mist_row = 135, .fog_row = 134,
    .rings_top = 146, .rings_depth = 32,
    .mirror = MIRROR_CALM, .metal_glow = .03,
    .build = build, .sun = sun, .moon = moon,
    .animate = draw_petals,
};
