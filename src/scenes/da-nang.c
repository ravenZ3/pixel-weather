#include "art/brushes.h"
#include "render/frame.h"
#include <string.h>
#include "scenes/scene.h"

// ---------- drawing Da Nang: the Golden Bridge, held up by two stone hands ----------
#define SEA_LINE 87

typedef struct { double x, y, r; } Joint;

// A stone finger or palm: a chain of round joints, lit from the upper left as one smooth body, cracked, weathered and mossy.
// how far it bulges toward us, under 0 outside
static double swell_at(const Joint *j, int n, double x, double y, double *along_it) {
    double best = -99;
    for (int i = 0; i < n - 1; i++) {
        double dx = j[i + 1].x - j[i].x, dy = j[i + 1].y - j[i].y,
            u = CLAMP(((x - j[i].x) * dx + (y - j[i].y) * dy) / (dx * dx + dy * dy), 0, 1);
        double r = mix(j[i].r, j[i + 1].r, u), d = hypot(x - j[i].x - dx * u, y - j[i].y - dy * u),
            h = d < r ? sqrt(r * r - d * d) : r - d;
        if (h > best) { best = h; if (along_it) *along_it = i + u; }
    }
    return best;
}

static void stone_limb(Picture *pic, const Joint *j, int n, int seed, double shade) {
    double x0 = 999, x1 = 0, y0 = 999, y1 = 0;
    for (int i = 0; i < n; i++) {
        x0 = MIN(x0, j[i].x - j[i].r);
        x1 = MAX(x1, j[i].x + j[i].r); y0 = MIN(y0, j[i].y - j[i].r); y1 = MAX(y1, j[i].y + j[i].r);
    }
    EACH(half(x0), x1 + 1, half(y0), MIN(y1 + 1, PIC_H)) {
        double at = 0, h = swell_at(j, n, x, y, &at);
        if (h < 0) continue;
        double hx = (MAX(swell_at(j, n, x + .7, y, NULL), 0) - MAX(swell_at(j, n, x - .7, y, NULL), 0)) / 1.4,
            hy = (MAX(swell_at(j, n, x, y + .7, NULL), 0) - MAX(swell_at(j, n, x, y - .7, NULL), 0)) / 1.4;
        double light = (hx * .62 + hy * .5 + .62) / sqrt(1 + hx * hx + hy * hy), t = .22 + light * .78 - shade;
        t += (fbm(x / 2.6 + seed, y / 2.6) - .5) * .5 + speck(x, y) * .1; // weathered
        double fold = at - floor(at), r = j[(int)floor(at)].r;
        if (floor(at) >= 1 && fold * 8 < .55 && r < 9 && h > r * .12) t -= .32; // a crease at each knuckle
        if (fabs(noise(x / 5 + seed, y / 6.5) - .5) < .022) t -= .26; // cracks
        double moss = fbm(x / 5 + seed * 3, y / 5) + (y - y0) / (y1 - y0) * .1 - light * .08;
        // thins out at its edges
        gboolean green = (moss - (r > 9 ? .67 : .635)) / .05 > bayer(floor(x * 2), floor(y * 2)) && h > .8;
        if (h < 1.1 && (hx < .2 || hy < -.2)) { t = .03; green = FALSE; } // dark edge away from the light
        put(pic, x, y, green ? MOSS : WORN, green ? .1 + t * .75 : t);
    }
}

static const double far_rail[][2] = { { -1, 167 }, { 22, 153.5 }, { 47, 142 }, { 95, 127 }, { 132, 116.5 }, { 170, 110.6 },
    { 200, 108.6 }, { 231, 107.8 } };

static const double near_rail[][2] = { { 15, 187 }, { 26.5, 179.5 }, { 57, 160 }, { 78, 148.5 }, { 100, 138.4 }, { 132, 126.4 },
    { 163, 118 }, { 197, 112.8 }, { 231, 111.2 } };

static const double keel[][2] = { { 40, 187 }, { 50, 181 }, { 76, 167.5 }, { 106, 150 }, { 132, 137.4 }, { 163, 126.2 },
    { 197, 118.6 }, { 231, 116.4 } };

#define LINE(p, x) along(p, G_N_ELEMENTS(p), x)

static double nearness(double x) { return CLAMP(1 - x / 200, 0, 1); }

static void visitor(Picture *pic, double x, double y, double tall, int m, double t) { // y is where they stand
    double w = half(MAX(tall * .26, 1)), l = half(x - w / 2), big = tall > 9;
    box(pic, l - .5, l + w + 1.5 + big, y - .5, y + .5, PLANK, .08); // shadow
    box(pic, l, l + half(w * .45), half(y - tall * .45), y, ROOF, .2);
    box(pic, l + w - half(w * .45), l + w, half(y - tall * .45), y - .5 * big, ROOF, .08);
    box(pic, l, l + w, half(y - tall * .82), half(y - tall * .42), m, t);
    box(pic, l + w - .5, l + w, half(y - tall * .82), half(y - tall * .42), m, t - .3);
    if (big) {
        box(pic, l - .5, l, half(y - tall * .78), half(y - tall * .5), m, t + .15);
        box(pic, l + w, l + w + .5, half(y - tall * .78), half(y - tall * .5), m, t - .35);
    }
    double hw = big ? 1.5 : 1, hl = half(x - hw / 2);
    box(pic, hl, hl + hw, half(y - tall), half(y - tall * .82), SAND, .5);
    box(pic, hl, hl + hw, half(y - tall), half(y - tall) + .5 + .5 * big, ROCK, .04);
}

static void build(Picture *pic) {
    static const double isles[][2] = { { 80, 88 }, { 88, 84.5 }, { 96, 82.6 }, { 106, 84.5 }, { 116, 86 }, { 123, 88 },
        { 172, 88 }, { 180, 85.5 }, { 190, 84.5 }, { 200, 84 }, { 211, 81 }, { 220, 83.5 }, { 231, 85 } };
    static const double ridge[][2] = { { -1, 84 }, { 12, 81 }, { 26, 86 }, { 40, 79.5 }, { 55, 76 }, { 68, 81 }, { 84, 88 },
        { 100, 95 }, { 118, 101 }, { 138, 107.5 }, { 152, 112 }, { 170, 114 }, { 231, 112 } };
    static const double spur[][2] = { { -1, 110 }, { 14, 109 }, { 30, 114 }, { 48, 123 }, { 70, 130 }, { 100, 128 }, { 130, 124 },
        { 160, 120 }, { 200, 118 }, { 231, 117 } };
    box(pic, 0, W, SEA_LINE, 122, LAKE, 0);
    for (double x = 80; x < W; x += .5) {
        double top = LINE(isles, x) + (noise(x / 3, 7) - .5);
        if (x > 122 && x < 173) continue;
        for (double y = half(top); y < (x > 172 ? 88 + 5.5 * smooth((x - 184) / 30) : 88.5); y += .5)
            put(pic, x, y, y > top + 1 && bayer(floor(x * 2), floor(y * 2)) > .5 && x > 184 ? MEADOW
                : FAR, .6 + (noise(x / 3 + y / 3, 8) - .5) * .8);
    }
    for (double x = 0; x < W; x += .5) { // green mountains running down to the sea
        double top = LINE(ridge, x) + (noise(x / 5, 15) - .5) * 2 + (noise(x / 1.3, 16) - .5) * .9;
        for (double y = half(top); y < 135; y += .5) {
            double deep = y - top, u = x + deep * (.5 - 1.4 * smooth((x - 16) / 20) + 1.9 * smooth((x - 45) / 20)),
                fold = noise(u / 8, 19 + y / 40) - noise((u + 3) / 8, 19 + y / 40), fine = noise(x / 1.4, y / 1.2 + 3) - .5;
            double t = .52 + fold * 1.7 + fine * .5 - deep * .006 + (deep < 1.5 ? .15 : 0);
            put(pic, x, y, bayer(floor(x * 2), floor(y * 2)) < .42 - deep * .006 ? MEADOW : LEAF, t);
        }
    }
    // the nearer woods, shadow first
    for (double x = 0; x < W; x += .5) {
        double top = LINE(spur, x) + (noise(x / 4, 25) - .5) * 4;
        for (double y = half(top); y < PIC_H; y += .5) put(pic, x, y, LEAF, .16 + (noise(x / 2, y / 1.6) - .5) * .4);
    }
    for (int row = 0; row < 7; row++) for (int i = 0; i < 26; i++) { // then round crowns, bigger toward us
        double x = i * 9.4 + hash(i, row + 900) * 8 - 6, y = LINE(spur, x) + 3 + row * 9.5 + hash(i, row + 910) * 5,
            r = 4 + row * .75 + hash(i, row + 920) * 2.5;
        if (y < PIC_H + 6) tree(pic, x, y, r * 1.25, r * .85, 900 + i + row * 26, LEAF);
    }

    // the far hand, then the near one: what is behind the bridge
    static const Joint far1[] = { { 161.5, 102, 3.3 }, { 162, 108, 3.6 }, { 163.5, 118, 3.8 } }, far2[] = { { 166, 97.5, 3.2 },
        { 166.5, 105, 3.5 }, { 167.5, 118, 3.7 } }, far3[] = { { 171, 94, 3.2 }, { 171.3, 102.5, 3.5 }, { 172, 118, 3.7 } },
        far4[] = { { 176.5, 98, 3.1 }, { 177.5, 105.5, 3.4 }, { 179, 118, 3.7 } };
    stone_limb(pic, far4, 3, 24, .02);
    stone_limb(pic, far1, 3, 21, .02); stone_limb(pic, far2, 3, 22, .02); stone_limb(pic, far3, 3, 23, 0);
    static const Joint far_palm[] = { { 167, 124, 5 }, { 180, 134, 8 }, { 192, 139, 10 }, { 204, 136, 8 } };
    stone_limb(pic, far_palm, 4, 25, .12);
    static const Joint near1[] = { { 42, 111.5, 6.2 }, { 45.5, 125, 6.6 }, { 52, 138, 7.4 }, { 58, 150, 9 } },
        near2[] = { { 57.8, 103, 5.3 }, { 59, 117, 5.6 }, { 61.5, 130, 6 }, { 64, 146, 7 } }, near3[] = { { 73.2, 107.5, 5.2 },
        { 72.8, 119, 5.5 }, { 71.5, 130, 6 }, { 71, 142, 6.5 } }, near4[] = { { 86, 113.6, 4.6 }, { 85.5, 122.5, 4.9 },
        { 84, 136, 5.4 } };
    stone_limb(pic, near4, 3, 34, .03);
    stone_limb(pic, near3, 4, 33, .02); stone_limb(pic, near2, 4, 32, 0); stone_limb(pic, near1, 4, 31, 0);
    static const Joint near_palm[] = { { 78, 186, 9 }, { 92, 176, 13 }, { 112, 168, 15 }, { 130, 184, 16 } };
    stone_limb(pic, near_palm, 4, 35, .16);

    // steel trees that carry the bridge
    static const double props[][3] = { { 151, 158, 1.9 }, { 218.5, 141, 1.3 } };
    for (int i = 0; i < 2; i++) {
        double middle = props[i][0], foot = props[i][1], w = props[i][2], top = LINE(keel, middle) - 1, fork = top + 9 * w / 1.9;
        for (double y = half(top); y < fork; y += .5) for (int side = -1; side <= 1; side++) {
            double c = middle + side * (fork - y) * .85;
            for (double v = -w * .45; v < w * .45; v += .5) put(pic, c + v, y, IRON, v < 0 ? .7 : .2);
        }
        EACH(half(middle - w), middle + w, half(fork), foot)
            put(pic, x, y, IRON, x < middle - w * .3 ? .85 : x < middle + w * .3 ? .5 : .1);
    }
    static const double crags[][4] = { { 189, 151, 8, 6 }, { 202, 146, 9, 6.5 }, { 213, 149, 8, 6 }, { 197, 154, 9, 5 },
        { 159, 173, 9, 6 }, { 170, 177, 9, 6 }, { 153, 180, 8, 5 } };
    for (guint i = 0; i < G_N_ELEMENTS(crags); i++) boulder(pic, crags[i][0], crags[i][1], crags[i][2], crags[i][3], 940 + i);

    // the bridge itself: far railing, planks, people, then the near railing over a golden beam
    for (double x = 0, bars = 0; x < W; x += .5) {
        double k = nearness(x), top = LINE(far_rail, x), base = top + 3.2 + 5.5 * k, near = LINE(near_rail, x), was = bars;
        bars += .5 / (1 + 1.9 * k); // so many bars so far; every fourth is a post
        gboolean slat = floor(bars) > floor(was), post = slat && (int)bars % 4 == 0;
        for (double y = half(top); y < base; y += .5) {
            gboolean bar = y < half(top) + .5 + (k > .4) * .5, mid = y == half(mix(top, base, .5));
            if (bar || post || mid || (slat && k > .15)) put(pic, x, y, IRON, bar ? 1 : post ? .85 : mid ? .7 : .36);
        }
        for (double y = half(base); y < MIN(near + 1, PIC_H); y += .5) {
            double v = (y - base) / MAX(near - base, .5), wide = 1.5 + (k > .45) * .5 + (k > .75) * .5,
                board = fmod(half(y - x * .125 + 400), wide);
            put(pic, x, y, PLANK, (y < base + 1 ? .28 : .78 - v * .14) - (board < .5 ? .24
                : 0) + (hash((int)(half(y - x * .125 + 400) / wide), 5) - .5) * .16);
        }
    }
    visitor(pic, 40, 163, 14, AZURE, .5);
    visitor(pic, 45.5, 162, 12.5, BUTTER, .55);
    visitor(pic, 67, 147.5, 12.5, RED, .6);
    visitor(pic, 73.5, 146, 12, BUTTER, .4);
    for (double v = 0; v < 2; v += .5) box(pic, 73.5 - .5 - v, 74 + v, 133 + v, 133.5 + v, BUTTER, v < 1 ? 1 : .7);
    /* a straw hat */ visitor(pic, 135.5, 122.5, 7, RED, .5);
    visitor(pic, 138.5, 122, 6.5, STONE, .7); visitor(pic, 143, 120.5, 6.5, STONE, .9); visitor(pic, 218, 111, 5, AZURE, .4);
    for (double x = 14, bars = 0; x < W; x += .5) {
        double k = nearness(x), near = LINE(near_rail, x), low = LINE(keel, x), beam = mix(near, low, .56), was = bars;
        bars += .5 / (1 + 1.6 * k);
        gboolean slat = floor(bars) > floor(was), post = slat && (int)bars % 5 == 0;
        for (double y = half(near); y < MIN(low, PIC_H); y += .5) {
            if (y < beam) { // openwork over the shaded boards
                double v = (y - near) / (beam - near);
                gboolean bar = y < half(near) + .5 + (k > .3) * .5, mid = y == half(mix(near, beam, .4)) && k > .15;
                if (bar || slat || mid || v > .86) put(pic, x, y, IRON, bar ? 1 : v > .86 ? .3 : post ? .95 : mid ? .8 : .6);
                else put(pic, x, y, PLANK, .3 - v * .12);
            } else { double v = (y - beam) / (low - beam); put(pic, x, y, IRON, v < .16 ? .98 : v < .3 ? .74 : v < .36 ? .3
                : v < .68 ? .55 - v * .2 : v < .74 ? .5 : .2 - v * .12); }
        }
    }

    // thumbs, in front of it
    static const Joint far_thumb[] = { { 198, 105, 4.4 }, { 200, 113, 4.8 }, { 203, 123, 6 }, { 205, 135, 7.5 } };
    stone_limb(pic, far_thumb, 4, 26, 0);
    static const Joint near_thumb[] = { { 104.5, 126, 8.2 }, { 108, 140, 8.6 }, { 112, 153, 10 }, { 121, 169, 15 },
        { 137, 190, 20 } };
    stone_limb(pic, near_thumb, 5, 36, 0);

    static const double bush[][4] = { { 6, 143, 11, 7 }, { 20, 141, 8, 5 }, { 2, 152, 9, 6 }, { 222, 158, 13, 10 },
        { 205, 165, 11, 7 }, { 226, 172, 13, 9 }, { 190, 172, 9, 6 }, { 207, 179, 13, 7 }, { 184, 181, 9, 5 },
        { 162, 186, 9, 5 } };
    for (guint i = 0; i < G_N_ELEMENTS(bush); i++)
        if (i > 2) tree(pic, bush[i][0], bush[i][1], bush[i][2], bush[i][3], 960 + i, LEAF);
}

static void draw_lanterns(Frame *f) { // on the far railing
    const Picture *pic = &f->art->picture;
    double on = after_dark(f) ? 1 : MAX(f->mood.storm, f->mood.fog) * .6;
    if (on <= 0) return;
    for (double x = 30; x < W; x += 12) {
        int px = x * 2, py = LINE(far_rail, x) * 2; if (pic->material[py][px] != IRON) continue;
        for (int j = 0; j < 2; j++) {
            fleck(f, px + j, py - 1, 0xfff0c0, on); fleck(f, px + j, py - 2, 0xffdc8c, on * .8);
        }
        fleck(f, px - 1, py - 1, 0xffc25e, on * .5); fleck(f, px + 2, py - 1, 0xffc25e, on * .5);
    }
}

static const Ramp gilded[LIGHTS] = { // gilded steel; floodlit at night
    [DAWN] = { 0x8a4438, 0xe09a48, 0xffe09a },
    [MORNING] = { 0x7a5226, 0xdca03c, 0xffe48e },
    [NOON] = { 0x855018, 0xe8a828, 0xffec90 },
    [GOLDEN] = { 0x74451c, 0xe2982c, 0xffe07c },
    [DUSK] = { 0x74301e, 0xe08a28, 0xffd860 },
    [NIGHT] = { 0x8a4a10, 0xf0a42c, 0xfff09c },
    [STORM] = { 0x4a3818, 0xa87c2c, 0xe4c060 },
    [RAIN] = { 0x5e481e, 0xb88c38, 0xecca74 },
    [GRAY] = { 0x6e5020, 0xcc9836, 0xf6d880 },
    [FOG] = { 0x9c8c62, 0xc4ac70, 0xdccc98 },
    [SNOW] = { 0x6a5430, 0xc89c48, 0xf8e0a0 },
};

static void tint(Palette *pal) {
    memcpy(pal->metal, gilded, sizeof gilded);
    // deep mountain green
    for (int i = 0; i < LIGHTS; i++)
        if (i != NIGHT && i != SNOW && i != FOG)
            for (int k = 0; k < 3; k++)
                pal->leaves[i][k] = blend(times(pal->leaves[i][k], 0xd8e8dc), pal->paints[i].grass[k], k == 2 ? .3 : .2);
    // moss
    for (int k = 0; k < 3; k++) {
        pal->paints[DAWN].grass[k] = (guint32[]){ 0x45405a, 0x7e7a62, 0xb8a87c }[k];
        pal->paints[DUSK].grass[k] = (guint32[]){ 0x2c2230, 0x625034, 0xa8843e }[k];
    }
    // violet evenings
    static const guint32 sky[8] = { 0x75558c, 0x865a8c, 0x9d6188, 0xbd6c7c, 0xdc7f66, 0xf09755, 0xf8ae54, 0xfcc466 };
    memcpy(pal->colors[DUSK].sky, sky, sizeof sky);
    pal->colors[DUSK].cloud[0] = 0x93587f; pal->colors[DUSK].cloud[1] = 0xd8765f; pal->colors[DUSK].ink[0] = 0x3a1f38;
    // palms stay green at sunrise
    pal->leaves[DAWN][0] = 0x3c3c50; pal->leaves[DAWN][1] = 0x7a7a5c; pal->leaves[DAWN][2] = 0xd2b884;
    pal->paints[DUSK].lake[0] = 0x6a4468; pal->paints[DUSK].lake[1] = 0xeba06c;
    for (int k = 0; k < 3; k++) {
        pal->paints[DUSK].far[k] = (guint32[]){ 0x7e4a68, 0xa05e6c, 0xd08064 }[k];
        pal->paints[DUSK].stone[k] = (guint32[]){ 0x3e2440, 0x94586a, 0xf0a878 }[k];
        pal->paints[DUSK].wood[k] = (guint32[]){ 0x5e3a5e, 0x7c4c66, 0x9c6068 }[k];
        pal->leaves[DUSK][k] = (guint32[]){ 0x2c1c2c, 0x5a4430, 0xb08a3c }[k];
    }
}

static void lamps(float *light) {
    for (double x = 30; x < W; x += 12) light[MIN((int)(LINE(far_rail, x) * 2), PIC_ROWS - 1) * COLS + (int)(x * 2)] = 16;
}

// out of the sea and back into it
static Point sun(double k) { return (Point){ 128 + 6 * k - 22 * sin(k * G_PI), 88 - 49 * sin(k * G_PI) }; }
static Point moon(double k) { return (Point){ 60 + k * 58, 58 - 8 * sin(k * G_PI) }; }

const Scene da_nang = { // the Golden Bridge, held up by two stone hands
    .name = "da-nang",
    .horizon = SEA_LINE, .shore = SEA_LINE, .mist_row = 122, .fog_row = 134,
    .mirror = MIRROR_CALM, .metal_glow = .12,
    .build = build, .sun = sun, .moon = moon,
    .tint = tint, .lamps = lamps, .animate = draw_lanterns,
};
