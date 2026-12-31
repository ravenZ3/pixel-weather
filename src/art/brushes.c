#include "art/brushes.h"

#define ROCK_FOOT 158 // crags are drawn down to here

double masonry(double x, double y) { // courses of blocks with thin joints
    int row = floor(y / 2), i = floor(x * 2) + row % 2 * 3, block = floor(i / 6.0);
    double t = (hash(block, row + 400) - .5) * .17;
    if (fmod(y, 2) >= 1.5) t -= .1; else if (i % 6 == 0) t -= .08;
    return t + speck(x, y) * .05;
}

void window(Picture *pic, double x0, double y0, double w, double h) { // pointed arch, bars, sill
    double lamp = hash((int)(x0 * 3) + 1, (int)y0 + 77), mid = x0 + half(w / 2);
    EACH(x0, x0 + w, y0, y0 + h) {
        double in = w < 2 ? 0 : MAX(0, w / 2 - .5 - (y - y0) * .9);
        if (x < x0 + in || x >= x0 + w - in) { if (w >= 3) put(pic, x, y, STONE, .22); continue; }
        gboolean bar = (w >= 2 && x == mid && y > y0 + 1) || (w >= 3 && h >= 6 && fmod(y - y0, 3) == 2.5);
        put(pic, x, y, bar ? ROOF : WINDOW, bar ? .08 : lamp);
    }
    if (w >= 2) box(pic, x0 - .5, x0 + w + .5, y0 + h, y0 + h + .5, STONE, 1);
}

double round_light(double x, double x0, double x1) { // sun from the left; x1 is past the end
    double u = (x + .25 - x0) / (x1 - x0);
    return u < .26 ? .72 + u * 1.05 : .99 - (u - .26) * 1.15;
}

void drum(Picture *pic, double x0, double x1, double top, double base) { // round tower
    EACH(x0, x1, top, base) put(pic, x, y, STONE, x >= x1 - .5 ? .03 : round_light(x, x0, x1) + masonry(x, y));
}

void ring(Picture *pic, double x0, double x1, double y0) { // moulding: a lit edge and its shadow
    for (double x = x0; x < x1; x += .5) {
        put(pic, x, y0, STONE, round_light(x, x0, x1) + .2);
        put(pic, x, y0 + .5, STONE, round_light(x, x0, x1)); put(pic, x, y0 + 1, STONE, .06);
    }
}

void spire(Picture *pic, double cx, double r, double tip, double base) { // shingled roof with a dark eave; cx is its middle
    for (double y = tip; y < base + 1; y += .5) {
        double k = (y - tip) / (base - tip), wide = .3 + (r + .2) * (k * .93 + .07 * pow(k, 6)), a = half(cx - wide + .25),
            b = half(cx + wide + .25);
        int row = floor((y - tip) / 1.5);
        for (double x = a; x < b; x += .5) {
            // shingles bunch up toward the edges
            double u = b - a > .5 ? (x - a) / (b - a - .5) : .4, turn = asin(CLAMP(u * 2 - 1, -1, 1)) * r * .75;
            double t = .98 - u * .92 + (hash((int)floor(turn + row % 2 * .5 + 50), row) - .5) * .2;
            if (fmod(y - tip, 1.5) >= 1) t -= .13;
            put(pic, x, y, ROOF, y >= base + .5 ? .02 : y >= base ? .2 - u * .1 : x >= b - .5 && b - a > 1 ? .02 : t);
        }
    }
    for (double y = tip - 3; y < tip; y += .5) put(pic, cx, y, ROOF, y == half(tip - 2) ? .75 : .2);
}

void wall(Picture *pic, double x0, double x1, double top, double base, double light) {
    EACH(x0, x1, top, base) put(pic, x, y, STONE, (y < top + 1 ? light - .35 : x >= x1 - .5 ? .15 : light) + masonry(x, y));
}

void gable(Picture *pic, double c, double r, double tip, double eaves, double base) { // steep front with coping stones
    double cx = c + .5;
    for (double y = tip; y < base; y += .5) {
        double w = y < eaves ? .3 + (r + .2) * (y - tip) / (eaves - tip) : r + .5, a = half(cx - w + .25), b = half(cx + w + .25);
        for (double x = a; x < b; x += .5)
            put(pic, x, y, STONE, x >= b - .5 ? .05 : y < eaves ? x < a + 1 ? 1 : x >= b - 1 ? .3 : x < a + 1.5 ? .3
                : .8 + masonry(x, y) : x < a + .5 ? 1 : .8 + masonry(x, y) - (x >= b - 1.5 ? .25 : 0));
    }
    for (double y = tip - 2; y < tip; y += .5) put(pic, cx, y, STONE, y == half(tip - 1.5) ? 1 : .4);
}

void shingles(Picture *pic, double x, double y, double top, double light) { // one pixel of a flat roof
    int row = floor((y - top) / 1.5);
    put(pic, x, y, ROOF, light + (hash((int)floor(x * .8 + row % 2 * .5), row + 7) - .5) * .22 - (fmod(y - top, 1.5) >= 1 ? .14
        : 0));
}

double along(const double (*p)[2], int n, double at) { // height of an outline given as points
    for (int i = 1; i < n; i++)
        if (at <= p[i][0]) return mix(p[i - 1][1], p[i][1], CLAMP((at - p[i - 1][0]) / (p[i][0] - p[i - 1][0]), 0, 1));
    return p[n - 1][1];
}

// Rock made of slanted slabs that lean away from the middle: lit on the upper left, a deep crack under each.
void crag(Picture *pic, const double (*edge)[2], int n, int middle) {
    for (double x = edge[0][0]; x < edge[n - 1][0]; x += .5) {
        double from = half(along(edge, n, x) + (noise(x / 1.3, 51) - .5) * 2);
        for (double y = from; y < ROCK_FOOT; y += .5) {
            double joint = middle + (y - 134) * .15 + (noise(y / 5, middle) - .5) * 6;
            gboolean left = x < joint;
            double wob = (noise(x / 9, y / 9 + 40) - .5) * 7 + (noise(x / 2.2, y / 2.2 + 9) - .5) * 1.8,
                slant = left ? x + y * .95 : 400 - x + y * .8;
            double p = (slant + wob) / 10.5;
            int slab = floor(p);
            double fp = p - slab, q = (left ? y - x * .5
                : y + x * .5) / 13 + hash(slab, left) * 7 + (noise(x / 2, y / 2 + 80) - .5) * .12, fq = q - floor(q);
            double rank = hash(slab, (int)floor(q) + 300), t;
            if (left)
                t = fp < .1 ? .02 : fp < .3 ? .26 : fp < .36 ? 1 : fp < .62 ? .92 - rank * .3 : .62 - rank * .2 - (fp - .62) * .7;
            else t = fp < .1 ? .02 : fp < .42 ? .28 : fp < .8 ? .8 - rank * .35 : fp > .94 ? .75 : .42;
            if (fq > .93) t = .06; else if (fq > .76) t *= .6; else if (fq < .06) t += .15;
            if (fabs(x - joint) < 1) t = .05;
            double vein = noise((x + (left ? y : -y)) / 1.6, (left ? y - x : y + x) / 7); // strata and hairline cracks
            t += (vein - .5) * .26;
            if (fabs(noise(x / 4 + 30, y / 4) - .5) < .025 && t > .3) t *= .5;
            t *= 1 - .4 * smooth((y - 140) / 18);
            double moss = noise(x / 7, y / 4 + 70) + (noise(x / 1.5, y / 1.2 + 70) - .5) * .35 - (y - from) / 24 - (y - 136) / 40;
            gboolean green = moss > .22 && t > .1;
            put(pic, x, y, green ? GRASS : ROCK, y >= ROCK_FOOT - .5 ? .02 : t + speck(x, y) * (green ? .3 : .1));
        }
    }
}

void fir(Picture *pic, double cx, double base, double height, int m, double t) {
    double step = MAX(1.5, height / 9);
    for (double y = 0; y < height; y += .5) {
        double k = y / height, tier = fmod(y, step) / step, wide = y < 1.5 ? .25 : height * .25 * k * (.45 + .7 * tier);
        double l = wide + speck(cx * 3, y) * 1.6 * k, r = wide + speck(cx * 5 + 9, y) * 1.6 * k;
        if (y > height - 1.5) l = r = MAX(.5, height * .02);
        for (double x = -half(MAX(l, 0)); x <= MAX(r, 0); x += .5)
            if (y < 2 || tier < .85 || hash((int)((cx + x) * 2), (int)(y * 2)) > .35)
                put(pic, cx + x, base - height + y, m, t + (x < 0 ? .12 : 0) * (m != FRONT));
    }
}

// A mountain wall: steep faces between gullies, green on the ledges, paler toward the foot.
void mountain(Picture *pic, const double (*edge)[2], int n, int seed, double haze, double green) {
    for (double x = edge[0][0]; x < edge[n - 1][0]; x += .5) {
        double rough = (noise(x / 4, seed) - .5) * 5 + (noise(x / 1.2, seed + 1) - .5) * 1.8, top = along(edge, n, x) + rough;
        for (double y = half(top); y < 146; y += .5) {
            double deep = y - top, bend = (noise(x / 14, y / 30 + seed) - .5) * 9, u = x + bend + deep * .12;
            double face = noise(u / 8, y / 60 + seed), groove = noise(u / 2.2, y / 16 + seed + 5),
                fine = noise(u / .9, y / 6 + seed + 9);
            double turn = noise((u + 2.5) / 8, y / 60 + seed) - face; // which way this face looks
            double slope = along(edge, n, x + 5) - along(edge, n, x - 5);
            double t = .5 + CLAMP(turn * 2.6, -.36, .36) - CLAMP(slope * .012, -.16, .2) + (groove - .5) * .5 + (fine - .5) * .22;
            if (groove < .26) t -= .16;
            double ledge = noise(x / 7 + deep * .06, y / 8 + seed + 20) + (noise(x / 1.6, y / 1.3 + seed) - .5) * .4;
            gboolean grass = deep < 2.5 + noise(x / 3, seed + 30) * 6 || ledge > 1.02 - green - deep * .0015;
            if (grass) t = .38 + (t - .5) * .5 + (noise(x / 1.3, y / 1.1 + seed) - .5) * .7 + (deep < 1.5 ? .25 : 0);
            double fade = CLAMP(haze + smooth((y - 104) / 40) * .45, 0, 1);
            put(pic, x, y, bayer(floor(x * 2), floor(y * 2)) < fade * .9 - .25 ? FAR : grass ? MEADOW
                : CLIFF, mix(t, .55, fade * .6));
        }
    }
}

// Leaves in round clumps, each lit from the upper left; the lower ones stand in front.
void tree(Picture *pic, double cx, double cy, double rx, double ry, int seed, int m) {
    int n = m == LEAF ? 7 + rx * ry / 9 : 8 + 3.2 * MAX(rx, ry) / MIN(rx, ry) + rx * ry / 5;
    for (int i = 0; i < n; i++) {
        double v = (i + .5) / n * 2 - 1, a = hash(i, seed) * 2 - 1, r = MIN(rx, ry) * (.3 + hash(i, seed + 1) * .22);
        double px = cx + a * (rx - r * .6) * sqrt(1 - v * v * .8), py = cy + v * (ry - r * .5);
        for (double y = half(py - r * 1.2); y < py + r * 1.2; y += .5) for (double x = half(px - r * 1.25); x < px + r * 1.25;
            x += .5) {
            double dx = (x - px) / r, dy = (y - py) / r, d = hypot(dx, dy) + (noise(x / .9 + seed, y / .9) - .5) * .55;
            if (d > 1) continue;
            double t = .56 - dx * .2 - dy * .4 - (y - cy) / ry * .14 - a * .1 + (noise(x / 1.1, y / .8 + seed) - .5) * .55;
            if (m == GRASS) t = t * .8 - .1; // pine needles are darker
            put(pic, x, y, m, d > .86 && dy > .1 ? (m == BLOOM ? .15 : .04) : t);
        }
    }
}

// A boulder: a few flat faces, a bright shoulder, a dark foot, moss on top.
void boulder(Picture *pic, double cx, double cy, double rx, double ry, int seed) {
    double lean = (hash(seed, 1) - .5) * .5;
    for (double y = half(cy - ry); y < cy + ry; y += .5) for (double x = half(cx - rx * 1.3); x < cx + rx * 1.3; x += .5) {
        double dy = (y - cy) / ry, dx = (x - cx) / rx + dy * lean, d = pow(pow(fabs(dx), 2.6) + pow(fabs(dy), 2.6),
            1 / 2.6) + (noise(x / 2.5, y / 2.5 + seed) - .5) * .22;
        if (d > 1) continue;
        double ridge = dx - .1 - (noise(y / 3, seed) - .5) * .5, t = ridge < 0 ? .78 + ridge * .15 - dy * .28 : .42 - dy * .22;
        if (fabs(ridge) < .07) t += .15;
        t += (noise(x / 1.4 + y * .3, y / 3 + seed) - .5) * .34;
        if (d > .85) t = dy > 0 || dx > .4 ? .02 : t + .12;
        if (noise(x / 3 + seed, y / 5) < .22) t *= .45; // cracks
        gboolean moss = dy < -.45 + (noise(x / 2, seed + 3) - .5) * .7;
        put(pic, x, y, moss ? GRASS : ROCK, moss ? .72 - dx * .25 + speck(x, y) * .4 : t + speck(x, y) * .08);
    }
}

void limb(Picture *pic, double x0, double y0, double x1, double y1, double w0, double w1, double sag) { // a crooked branch
    double len = hypot(x1 - x0, y1 - y0);
    for (double u = 0; u <= 1; u += .25 / len) {
        double x = mix(x0, x1, u) + (noise(u * len / 7, x0 + y1) - .5) * 4 * sin(u * G_PI),
            y = mix(y0, y1, u) + sag * sin(u * G_PI) + (noise(u * len / 6, y0 + x1) - .5) * 3 * sin(u * G_PI), w = mix(w0, w1, u);
        for (double i = -w / 2; i <= w / 2; i += .5) {
            gboolean steep = fabs(y1 - y0) > fabs(x1 - x0);
            put(pic, x + (steep ? i : 0), y + (steep ? 0 : i), ROCK, i < -w / 4 && w > 1 ? .62
                : .16 + (noise(x * 1.5, y / 2) - .5) * .25);
        }
    }
}
