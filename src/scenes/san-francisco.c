#include "art/brushes.h"
#include "render/frame.h"
#include "scenes/scene.h"

// ---------- drawing San Francisco ----------
#define GATE 116 // the far side of the water

static const double street[][3] = { { 41, 124, 172 } };

static double cable_y(double x) {
    return x < 60 ? 62 + 45 * (1 - pow(x / 60, 1.25)) : x < 72 ? 62 : x < 119 ? 105 - 43 * pow((119 - x) / 47, 1.9)
        : x < 143 ? 105 - 17 * pow((x - 119) / 24, 1.8) : x < 149 ? 88 : 88 + 22 * pow((x - 149) / 16, .8);
}

static double deck_y(double x) { return 107 + pow(fabs(x - 88) / 70, 2) * 2.4; }

static void build_bridge(Picture *pic) {
    for (double x = 4; x < 164; x += .5) { // hangers, then the two cables
        gboolean far = x > 119;
        if (fmod(x, far ? 2.5 : 3.5) < .5)
            for (double y = half(cable_y(x)); y < deck_y(x); y += .5) if (fmod(y, 1) < .5 || far) put(pic, x, y, RED, .3);
        double y = cable_y(x), y2 = half(y + (deck_y(x) - y) * .27);
        if (x < 150) put(pic, x, y2, RED, .28);
        for (double v = 0; v < (far ? 1 : 1.5); v += .5) put(pic, x, y + v, RED, v ? .35 : .85);
    }
    // stiffened by a truss
    for (double x = 0; x < 161; x += .5) for (double y = half(deck_y(x)); y < deck_y(x) + (x > 119 ? 3 : 4); y += .5) {
        double v = y - half(deck_y(x));
        put(pic, x, y, RED, v < .5 ? 1 : v < 1 ? .6 : v >= (x > 119 ? 2.5 : 3.5) ? .4 : fmod(x + v, 2) < .5
            || fmod(x - v + 200, 2) < .5 ? .55 : .1);
    }
    for (int n = 0; n < 2; n++) { // towers: two legs that step in, joined by struts
        double x0 = n ? 143 : 60, x1 = n ? 149.5 : 72.5, top = n ? 87 : 60, foot = n ? 119 : 130, leg = n ? 1.5 : 3.5;
        for (double y = top; y < foot; y += .5) {
            double k = (y - top) / (foot - top), step = n ? 0 : floor((1 - k) * 4) * .3, a = half(x0 + step), b = half(x1 - step);
            gboolean strut = fmod((y - top) * (n ? 2.1 : 1), 10.5) < (n ? 2.5 : 3.5) && y < deck_y(x0);
            for (double x = a; x < b; x += .5) {
                double in = MIN(x - a, b - .5 - x);
                if (in < leg)
                    put(pic, x, y, RED, x < a + .5 || (x >= b - leg && x < b - leg + .5) ? 1 : x >= b - .5
                        || (x < a + leg && x >= a + leg - .5) ? .15 : .62 - (fmod(y, 4) < .5 ? .15 : 0));
                else if (strut) {
                    double v = fmod((y - top) * (n ? 2.1 : 1), 10.5);
                    put(pic, x, y, RED, v < 1 ? .95 : v < (n ? 1.6 : 2.5) ? .55 : .2);
                }
                else if (y > deck_y(x) + 3 && (fabs(fmod(y - 111, 6) - (x - a - leg)) < .6
                    || fabs(6 - fmod(y - 111, 6) - (x - a - leg)) < .6))
                    put(pic, x, y, RED, .5);
            }
        }
        if (!n) { box(pic, x0 - .5, x0 + 2, top - 1.5, top, RED, .9); box(pic, x1 - 2, x1 + .5, top - 1.5, top, RED, .5); }
        else box(pic, x0, x1, top - .5, top, RED, .9);
        double r = n ? 5 : 12;
        EACH((x0 + x1) / 2 - r, (x0 + x1) / 2 + r, foot - 1.5, foot + (n ? .5 : 1.5)) put(pic, x, y, STONE, y < foot - 1 ? .95
            : y < foot ? .5 : .12);
    }
    for (double x = 0; x < 25; x += .5) for (double y = 111; y < 127; y += .5) { // the arch over the old fort
        double q = hypot((x - 12) / 12, (y - 127) / 12);
        if (q > 1.12 && (fmod(x, 3) < .5 || fabs(fmod(x + y, 6) - 3) < .4)) put(pic, x, y, RED, .45);
        else if (q > .98 && q <= 1.12) put(pic, x, y, RED, q > 1.06 ? .85 : .3);
    }
    EACH(23, 28, 104, 129) put(pic, x, y, STONE, y < 105 ? 1 : (x < 24.5 ? .9 : x < 26.5 ? .6 : .25) + masonry(x, y) * .5);
    EACH(0, 2.5, 104, 129) put(pic, x, y, STONE, y < 105 ? 1 : .55 + masonry(x, y) * .5);
}

// A painted wooden house: clapboard gable with white trim, bay windows, a porch, and its dark roof going back to the right.
static void lady(Picture *pic, double c, double r, double tip, double eaves, double base, int m, double back) {
    double cx = c + .25, mid = half(mix(eaves, base, .52));
    for (double y = tip; y < base; y += .5) {
        double k = CLAMP((y - tip) / (eaves - tip), 0, 1), from = cx + r * k;
        for (double x = half(from); x < cx + r + back; x += .5) {
            if (y < eaves) { if (x < cx + back + r * MIN(k * 3, 1)) shingles(pic, x, y, tip, .42 - k * .15); }
            else put(pic, x, y, m, .26 - (fmod(y, 1.5) < .5 ? .1 : 0));
        }
        double w = y < eaves ? .5 + r * k : r;
        for (double x = half(cx - w); x < cx + w; x += .5)
            put(pic, x, y, m, (x < cx + r * .4 ? .8 : .64) - (fmod(y, 1.5) < .5 ? .12 : 0));
        if (y < eaves + 1)
            for (int side = -1; side <= 1; side += 2)
                for (double i = -.5; i < 1.5; i += .5)
                    put(pic, cx + side * (.5 + (r + .7) * k - i) - (side > 0 ? .5 : 0), y, STONE, i < 1 ? (side < 0 ? 1 : .85)
                        : .1);
    }
    double beams[] = { eaves, mid };
    for (int i = 0; i < 2; i++) for (double x = half(cx - r - .5); x < cx + r + .5; x += .5) {
        put(pic, x, beams[i], STONE, 1);
        if (r > 5) put(pic, x, beams[i] + .5, STONE, .75);
        put(pic, x, beams[i] + (r > 5 ? 1 : .5), STONE, .1);
    }
    box(pic, half(cx - r), half(cx - r) + .5, eaves + 1, base, STONE, 1);
    if (r < 5) {
        for (int i = 0; i < 2; i++)
            for (double x = cx - r + 1; x < cx + r - 1; x += 2.5)
                box(pic, half(x), half(x) + 1, beams[i] + 1.5, beams[i] + 1.5 + (mid - eaves) * .5, WINDOW, hash(x * 2, i + 3));
        put(pic, c, (tip + eaves) / 2 + 1, WINDOW, .3); return;
    }
    double bay = r > 9 ? 2.5 : 1.5, tall = (mid - eaves) * .62;
    double at[] = { cx - r + 1.5, cx - r + 2.5 + bay, cx + r - 2.5 - bay * 2, cx + r - 1.5 - bay };
    for (int row = 0; row < 2; row++) for (int i = 0; i < 4; i++) {
        double x0 = half(at[i]), y0 = beams[row] + 2.5;
        if (row && i < 2) continue; // the porch is there
        box(pic, x0 - .5, x0 + bay + .5, y0 - .5, y0 + tall + .5, STONE, 1);
        double lamp = hash(x0 * 2, row + 9);
        EACH(x0, x0 + bay, y0, y0 + tall) put(pic, x, y, y == half(y0 + tall * .45) ? STONE
            : WINDOW, y == half(y0 + tall * .45) ? .8 : lamp);
    }
    double y0 = half(mix(tip, eaves, .5)); // attic
    box(pic, c - 1.5, c + 2, y0, y0 + r * .42, STONE, 1);
    box(pic, c - 1, c + 1.5, y0 + .5, y0 + r * .42 - .5, WINDOW, hash(c, 3));
    double d = half(cx - r + 2); // porch, door, steps
    box(pic, d - 1, d + 4.5, mid + 1.5, mid + 2.5, STONE, .95);
    box(pic, d - 1, d - .5, mid + 2, base, STONE, 1); box(pic, d + 4, d + 4.5, mid + 2, base, STONE, .9);
    box(pic, d - .5, d + 4, mid + 2.5, base - 2, ROOF, .06);
    box(pic, d + .5, d + 3, mid + 4, base - 2, RED, .32); box(pic, d + 1, d + 2.5, mid + 4.5, mid + 6.5, WINDOW, .2);
    for (double y = base - 2; y < base + 5; y += .5)
        for (double x = d - 1 - (y - base + 2) * .75; x < d + 4 - (y - base + 2) * .55; x += .5)
            put(pic, x, y, STONE, fmod(y, 1.5) < .5 ? .3 : .9);
}

static void car(Picture *pic, double x0, double y0, double w, int m) { // seen from behind, y0 is the road
    double h = w * .52;
    for (double y = 0; y < h; y += .5) for (double x = 0; x < w; x += .5) {
        double k = y / h, in = k < .45 ? w * (.2 - k * .22) : k > .85 ? 0 : 0;
        if (x < in || x >= w - in) continue;
        gboolean tyre = k > .82 && (x < w * .2 || x >= w * .8);
        if (k > .82 && !tyre) { put(pic, x0 + x, y0 - h + y, ROAD, .02); continue; }
        gboolean glass = k > .1 && k < .42 && x > in + .7 && x < w - in - 1.2, light = k > .5 && k < .64
            && (x < w * .17 || x >= w * .83);
        put(pic, x0 + x, y0 - h + y, tyre ? ROOF : glass ? WINDOW : light ? RED : m, tyre ? .02 : glass ? .95 : light ? .9
            : k < .1 ? 1 : k < .5 ? .75 : k < .75 ? .55 : .25);
    }
    for (double x = -1; x < w + 1.5; x += .5) put(pic, x0 + x, y0, ROAD, .05);
}

static void cable_car(Picture *pic, double x0, double y0) { // y0 is the road; the front faces us, the side goes back to the right
    double fw = 25;
    EACH(x0 + 2, x0 + fw + 10, y0 - .5, y0 + 1) put(pic, x, y, ROAD, .03);
    for (double x = x0 + fw; x < x0 + fw + 12; x += .5) { // side
        double k = (x - x0 - fw) / 12;
        for (double y = half(y0 - 26 + k * 3.5); y < y0 - 2 - k * 5; y += .5) {
            double v = (y - (y0 - 26 + k * 3.5)) / (24 - k * 8.5);
            gboolean gap = fmod(x - x0 - fw, 4) > 1 && v > .12 && v < .55;
            put(pic, x, y, gap ? WINDOW : v > .62 && v < .9 ? RED : IRON, gap ? .02 : v > .62 && v < .9 ? .28 : v >= .9 ? .05
                : .38);
        }
    }
    EACH(x0, x0 + fw, y0 - 26, y0 - 2) { // front
        double u = x - x0, v = y - y0 + 26;
        int m = IRON; double t = u < .5 ? 1 : u >= fw - .5 ? .15 : .72;
        if (v > 1.5 && v < 12) {
            double q = fmod(u - 1.5, 7.7);
            if (u > 1.5 && u < fw - 1.5 && q < 6) {
                m = WINDOW; t = q < .5 || v < 2.5 ? .95 : .03;
            }
        }
        else if (v >= 13.5 && v < 21) {
            m = STONE; t = v < 14 ? 1 : .9 - (u > fw * .7 ? .15 : 0);
            if (v > 15 && v < 19.5 && ((u > 2 && u < 9) || (u > fw - 9.5 && u < fw - 2.5))) { m = RED; t = v < 15.5 ? .2 : .5; }
            if (hypot(u - fw / 2, v - 17) < 1.8) { m = WINDOW; t = .001; } // headlamp
        } else if (v >= 21) t = v < 22 ? .9 : .06;
        put(pic, x, y, m, t);
    }
    for (double y = 0; y < 7; y += .5) { // stepped roof with a clerestory
        double in = y < 1.5 ? 6 - y : y < 4 ? 4 : -1 - (y - 4) * .3, end = fw + 11 - (y < 4 ? 3 : 0);
        for (double x = in; x < end; x += .5)
            put(pic, x0 + x, y0 - 33 + y, y >= 1.5 && y < 4 && fmod(x, 3) > .5 ? WINDOW : y < 4 ? ROCK : IRON, y >= 1.5 && y < 4
                && fmod(x, 3) > .5 ? .05 : y < .5 || (y >= 4 && y < 4.5) ? .95 : y >= 6 ? .1 : x > fw ? .35 : .6);
    }
    for (int i = 0; i < 2; i++) box(pic, x0 + 3 + i * 15, x0 + 7 + i * 15, y0 - 3, y0, ROOF, .03);
    box(pic, x0 + 2, x0 + fw - 2, y0 - 2, y0 - 1.5, IRON, .4);
}

static void build(Picture *pic) {
    static const double hills[][2] = { { -1, 99 }, { 16, 97 }, { 34, 101 }, { 58, 105 }, { 78, 104 }, { 94, 98 }, { 109, 94 },
        { 122, 98 }, { 136, 102 }, { 150, 101 }, { 160, 99 }, { 172, 103 }, { 186, 107 }, { 204, 104 }, { 231, 106 } };
    for (double x = 0; x < W; x += .5) {
        double back = 100 + (noise(x / 15, 3) - .5) * 9, top = along(hills, G_N_ELEMENTS(hills),
            x) + (noise(x / 3, 5) - .5) * 1.6;
        for (double y = half(back); y < GATE; y += .5) put(pic, x, y, FAR, .72);
        for (double y = half(top); y < GATE; y += .5) {
            double u = x - (y - top) * .9, fold = noise(u / 6, 9 + y / 30),
                t = .5 + (fold - noise((u + 2) / 6, 9 + y / 30)) * 3 + (noise(x / 1.5, y) - .5) * .4;
            put(pic, x, y, y > GATE - 4 + noise(x / 4, 8) * 5 ? CLIFF : bayer(floor(x * 2), floor(y * 2)) < (x < 60 ? .45
                : .22) ? FAR : MEADOW, t + .12);
        }
    }
    box(pic, 0, W, GATE, 158, LAKE, 0);
    // the pyramid downtown
    for (double y = 88; y < 116; y += .5) {
        double w = .3 + (y - 88) * .11;
        for (double x = half(192.5 - w); x < 192.5 + w; x += .5)
            put(pic, x, y, STONE, x < 192.5 ? .9 : .4 + (fmod(y, 2) < .5 ? .2 : 0));
    }
    build_bridge(pic);

    // the city runs down to the water
    for (int row = 0; row < 3; row++) for (int i = 0; i < 24; i++) {
        double x0 = 56 + i * 5.2 + row * 2, d = fabs(x0 - 117), top = 140 + row * 4 - d * .12 + hash(i, row + 13) * 3.5,
            w = 4 + hash(i, row + 14) * 2;
        int m = (int[]){ STONE, AZURE, BUTTER, STONE }[(int)(hash(i, row + 15) * 4)];
        if (hash(i, row + 16) < .2) { tree(pic, x0 + 2, top + 3, 3.5, 3.5, 500 + i + row * 30, LEAF); continue; }
        EACH(half(x0), x0 + w, half(top), 158) put(pic, x, y, y < top + 1.5 ? ROOF : fmod(x - x0, 1.5) < .5
            && fmod(y - top, 2.5) < 1 && x > x0 + .5 ? WINDOW : m, y < top + 1.5 ? .45 : fmod(x - x0, 1.5) < .5
            && fmod(y - top, 2.5) < 1 && x > x0 + .5 ? hash(x * 2, y) * 1.1 : x < x0 + w * .6 ? .68 : .4);
    }

    // the street, falling away from us
    for (double y = 153; y < PIC_H; y += .5) {
        double k = pow((y - 153) / 28, 1.05), l = 110 - 80 * k, r = 123 + 104 * k, c = 116 - 2 * k;
        for (double x = 0; x < W; x += .5) {
            double pave = 1 + 17 * k, t = .5 + (noise(x / 9, y / 1.5) - .5) * .22 + speck(x, y) * .06;
            if (x < l - pave - 2 || x > r + pave + 2) { put(pic, x, y, LEAF, .3 + (noise(x / 1.4, y) - .5) * .6); continue; }
            if (x < l || x > r) {
                double e = x < l ? l - x : x - r;
                put(pic, x, y, SAND, e < .5 + k ? 1 : e < 1 + k * 1.6 ? .3 : fmod(e, 6 * k + 1) < .5 ? .5 : .78); continue;
            }
            int m = ROAD;
            if (fabs(fabs(x - c) - .4 - k * .9) < .15 + k * .5) { m = BUTTER; t = 1; } // double line
            else if (fabs(x - mix(c, r, .52)) < .2 + k * .5 && fmod(k * 9, 1.6) < 1) { m = STONE; t = 1; }
            // rails, and the slot for the cable
            for (int i = 0; i < 3; i++) if (fabs(x - mix(l, c, .38 + i * .17)) < .15 + k * .3) t = i == 1 ? .1 : .16;
            put(pic, x, y, m, t);
        }
    }

    // left side
    for (double y = 126; y < 152; y += .5)
        for (double x = 0; x < 30 - MAX(0, 130 - y) * .8; x += .5)
            put(pic, x, y, y < 131 ? ROOF : AZURE, y < 131 ? .55 - (x > 22) * .2 : .5 - (fmod(y, 1.5) < .5 ? .1 : 0));
    for (int i = 0; i < 2; i++) box(pic, 20 + i * 5, 22 + i * 5, 135, 140, WINDOW, .3 * i + .2);
    EACH(29, 59, 132, 158) {
        double e = 52 + (y - 132) * .9;
        if (y < 140) {
            if (x > 31 - (y - 132) * .25 && x < e)
                put(pic, x, y, SAND, x < e - 7 ? .34 + (fmod(y, 1.5) < .5 ? -.12 : 0) + speck(x, y) * .1 : .1);
        }
        else put(pic, x, y, BUTTER, (x < 45 ? .42 : .72) - (fmod(y, 1.5) < .5 ? .08 : 0));
    }
    gable(pic, 51.5, 7, 131.5, 140, 158);
    window(pic, 50.5, 142, 1.5, 5); window(pic, 54, 142, 1.5, 5); window(pic, 33, 143, 2, 4); window(pic, 38, 143, 2, 4);
    tree(pic, 27, 154, 10, 6.5, 600, LEAF);
    tree(pic, 43, 157, 9, 6, 601, LEAF); tree(pic, 54, 158, 5, 4, 602, LEAF); tree(pic, 6, 162, 12, 7, 603, LEAF);
    for (double x = 0; x < 57; x += .5)
        for (double y = half(168 - x * .16); y < 173 - x * .19; y += .5)
            put(pic, x, y, SAND, y < 168.5 - x * .16 ? .95 : .3 + masonry(x, y));
    limb(pic, 11, 175, 10, 142, 3, 2, 0); limb(pic, 10, 150, 2, 140, 1.5, .8, 0); limb(pic, 10, 149, 19, 139, 1.5, .8, 0);
    tree(pic, 10, 135, 15, 11, 604, LEAF);

    // right side: the painted houses, small ones first
    lady(pic, 129, 3, 142, 146, 156, STONE, 3);
    lady(pic, 136, 3.5, 139, 144, 156.5, BUTTER, 3); lady(pic, 143.5, 4, 136, 141.5, 157, STONE, 4);
    lady(pic, 152.5, 5.5, 129, 137, 158.5, AZURE, 5);
    lady(pic, 166, 7, 122, 132, 160, STONE, 7); lady(pic, 184, 9, 111, 125, 163, BUTTER, 9);
    lady(pic, 208, 12, 98, 116, 165, AZURE, 14);
    box(pic, 221, 224, 93, 102, RED, .3); box(pic, 221, 222, 93, 102, RED, .55); box(pic, 220.5, 224.5, 92.5, 93.5, STONE, .8);
    tree(pic, 140, 156, 4, 3, 610, LEAF);
    tree(pic, 158, 159, 5, 3, 611, LEAF);
    tree(pic, 174, 162, 6, 3.5, 612, LEAF);
    tree(pic, 192, 165, 6, 4, 613, LEAF); tree(pic, 215, 169, 7, 5, 614, LEAF); tree(pic, 226, 163, 8, 8, 615, LEAF);
    limb(pic, 154, 164, 154, 152, 1.2, 1, 0); tree(pic, 154, 148, 7.5, 6, 616, LEAF);

    car(pic, 121, 159, 5.5, BUTTER); car(pic, 131, 162, 8, RED); car(pic, 143, 165, 11, AZURE); car(pic, 166, 173, 21, STONE);
    cable_car(pic, 60, 175);
    double x = street[0][0], y = street[0][1], foot = street[0][2];
    box(pic, x, x + 1.5, y + 2, foot, ROOF, .04);
    box(pic, x - 1, x + 2.5, foot - 3, foot, ROOF, .05); box(pic, x - 1.5, x + 3, foot - 1, foot, ROOF, .15);
    box(pic, x - 1, x + 2.5, y - 3, y + 2, WINDOW, .001);
    box(pic, x - 1.5, x + 3, y - 3.5, y - 3, ROOF, .05);
    box(pic, x - .5, x + 2, y - 4.5, y - 3.5, ROOF, .05); box(pic, x, x + 1.5, y - 6, y - 4.5, ROOF, .05);
}

// two sailing boats that take their time
static void draw_sails(Frame *f) {
    const Picture *pic = &f->art->picture;
    const Palette *pal = &f->art->palette;
    if (f->mood.storm > .3 || f->mood.fog > .5) return;
    int s = f->light[0];
    for (int i = 0; i < 2; i++) {
        int tall = i ? 15 : 22, x0 = (fmod(f->clock * (i ? .35 : .5) + (i ? 60 : 24), 130) + 74) * 2, foot = (i ? 256
            : 268) + (int)round(sin(f->clock * .9 + i * 2) * .7);
        guint32 sail = blend(pal->paints[s].stone[2], foam_color(s), .75), hull = pal->paints[s].stone[0];
        if (f->dim[0]) { sail = dim(sail); hull = dim(hull); }
        for (int v = 0; v < tall; v++) for (int u = -tall / 2; u <= tall / 2; u++) {
            double k = v / (double)tall;
            if (u == 0 || (u < 0 ? -u < k * tall * .4 && k > .2 : u < k * tall * .45)) {
                if (water(pic, x0 + u, foot - tall + v))
                    fleck(f, x0 + u, foot - tall + v, u == 0 ? hull : u > 0 ? blend(sail, hull, .22) : sail, 1);
            }
        }
        for (int v = 0; v < 3; v++)
            for (int u = -tall / 2 + v; u <= tall / 2 - v; u++)
                if (water(pic, x0 + u, foot + v)) fleck(f, x0 + u, foot + v, v < 1 ? sail : hull, 1);
        for (int v = 3; v < 11; v++)
            for (int u = -3; u <= 3; u++)
                if (hash(u + (int)(f->clock * 2), v) > .55 && water(pic, x0 + u, foot + v)) fleck(f, x0 + u, foot + v, sail, .35);
    }
}

static void draw_lamps(Frame *f) { // along the bridge
    const Picture *pic = &f->art->picture;
    double on = after_dark(f) ? 1 : MAX(f->mood.storm, f->mood.fog) * .6;
    if (on <= 0) return;
    for (double x = 3; x < 160; x += 5) {
        int px = x * 2, py = deck_y(x) * 2 - 2;
        if (pic->material[py][px] != STONE) {
            fleck(f, px, py, 0xffdc8c, on); fleck(f, px + 1, py, 0xffdc8c, on * .5); fleck(f, px, py - 1, 0xffdc8c, on * .4);
        }
    }
}

static void animate(Frame *f) { draw_sails(f); draw_lamps(f); }

static void lamps(float *light) { for (double x = 3; x < 160; x += 5) light[(int)(deck_y(x) * 2 - 2) * COLS + (int)(x * 2)] = 9; }

// Between the towers of the bridge.
static Point sun(double k) { return (Point){ 98 + 14 * k - 24 * sin(k * G_PI), 97 - 57 * sin(k * G_PI) }; }
static Point moon(double k) { return (Point){ 16 + k * 66, moon_overhead(k).y }; }

const Scene san_francisco = {
    .name = "san-francisco",
    .horizon = GATE, .shore = GATE, .mist_row = 118, .fog_row = 134,
    .rings_top = 118, .rings_depth = 17,
    .mirror = MIRROR_CALM, .metal_glow = .03,
    .build = build, .sun = sun, .moon = moon,
    .lamps = lamps, .animate = animate,
};
