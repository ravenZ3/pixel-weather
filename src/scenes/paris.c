#include "art/brushes.h"
#include "render/frame.h"
#include "scenes/scene.h"

// ---------- drawing Paris ----------
#define SEINE 142 // the river's far end, seen through the bridge

// x, light, foot
static const double lamps[][3] = { { 42, 135, 172 }, { 58, 134, 160 }, { 72, 132, 146 }, { 111, 129, 138 }, { 132, 128.5, 138 },
    { 153, 129, 138 }, { 190, 131, 140 }, { 214, 137, 144 }, { 227, 138, 146 } };

// A street front in perspective: slate mansard with dormers, a cornice, floors of tall windows, two of them with balconies.
static void front(Picture *pic, double x0, double x1, double roof0, double roof1, double top0, double top1, double base,
    int floors, double step, double light) {
    for (double x = x0; x < x1; x += .5) {
        double roof = lerp(x, x0, x1, roof0, roof1), top = lerp(x, x0, x1, top0, top1), at = (x - x0) / step, u = at - floor(at);
        int col = floor(at);
        for (double y = half(roof); y < base; y += .5) {
            if (y < top) {
                double k = (y - roof) / (top - roof);
                gboolean dormer = k > .3 && k < .92 && u > .22 && u < .78;
                if (dormer)
                    put(pic, x, y, u > .36 && u < .66 && k > .42 ? WINDOW : STONE, u > .36 && u < .66
                        && k > .42 ? hash(col + x0, 7) : k < .42 ? 1 : light);
                else put(pic, x, y, ROOF, k < .06 ? .9 : light - .12 - k * .2 + (noise(x, y * 1.5) - .5) * .2);
                continue;
            }
            double v = (y - top) / (base - top) * floors, f = v - floor(v);
            int row = floor(v);
            double lamp = hash(col * 7 + x0, row + 31), t = light + (noise(x / 2, y / 2 + x0) - .5) * .12;
            if (y < top + 1) put(pic, x, y, STONE, 1);
            else if (y < top + 2) put(pic, x, y, STONE, .12);
            else if (row == floors - 1) { // shops
                if (f < .12) put(pic, x, y, STONE, .95);
                else if (u > .15 && u < .85 && f > .28) put(pic, x, y, f < .42 ? RED : WINDOW, f < .42 ? .3 : lamp * .6);
                else put(pic, x, y, STONE, t - .15);
            // balcony
            } else if ((row == 0 || row == 3) && f > .74) put(pic, x, y, f < .8 || fmod(x, 1) < .5 ? ROOF : STONE, f < .8 ? .02
                : fmod(x, 1) < .5 ? .1 : t - .2);
            else if (f < .1) put(pic, x, y, STONE, .95);
            else if (f < .18) put(pic, x, y, STONE, t - .22);
            else if (u > .3 && u < .7 && f > .28) put(pic, x, y, WINDOW, lamp);
            else if (u > .2 && u < .8 && f > .22) put(pic, x, y, STONE, u < .5 ? 1 : .3);
            else put(pic, x, y, STONE, t);
        }
    }
}

static void chimney(Picture *pic, double x0, double x1, double top, double base) {
    EACH(x0, x1, top, base) put(pic, x, y, STONE, y < top + 1 ? 1 : (x < x1 - 1 ? .6 : .2) + masonry(x, y));
    for (double x = x0 + .5; x < x1 - .5; x += 1.5) {
        box(pic, x, x + .5, top - 2, top, RED, .5); box(pic, x + .5, x + 1, top - 2, top, RED, .15);
    }
}

static double iron_width(double y) {
    return y < 40 ? 1.6 : y < 94 ? 2.2 + 6 * pow((y - 40) / 54, 1.5) : y < 115 ? 9 + 7.2 * pow((y - 94) / 21, 1.15)
        : 16.4 + 8 * pow((y - 115) / 17, 1.1);
}

static void build_tower(Picture *pic, double c) {
    for (double y = 40; y < 133; y += .5) {
        // the opening between the legs
        double w = iron_width(y), in = y < 74 ? 0 : y < 94 ? (y - 74) * .11 : y < 98 ? 0 : y < 115 ? 2.6 + (y - 98) * .32
            : y < 118.5 ? 0 : 13.5 * sqrt(MAX(0, 1 - pow((133 - y) / 14, 2)));
        for (double x = half(c - w); x < c + w; x += .5) {
            double d = fabs(x + .25 - c), side = x < c ? 1 : 0, cell = y < 74 ? 3 : 4;
            if (d < in) { if (y > 118 && d > in - 1.2) put(pic, x, y, IRON, .85 - .4 * !side); continue; }
            gboolean rail = d > w - 1 || d < in + .7 || (y < 74 && d < .4), brace = fmod(x - c + y + 400, cell) < .5
                || fmod(y - (x - c) + 400, cell) < .5 || fmod(y, cell * 1.5) < .5;
            if (rail) put(pic, x, y, IRON, side ? .92 : .5);
            else if (brace) put(pic, x, y, IRON, (side ? .66 : .4) + speck(x, y) * .2);
            else if (y < 62) put(pic, x, y, IRON, .14 + speck(x, y) * .1);
        }
    }
    static const double decks[][3] = { { 93, 97, 10.5 }, { 114, 118.5, 18.5 }, { 38, 41, 3.4 } };
    for (int i = 0; i < 3; i++)
        EACH(c - decks[i][2], c + decks[i][2], decks[i][0], decks[i][1]) put(pic, x, y, IRON, y < decks[i][0] + .5 ? 1
            : y >= decks[i][1] - .5 ? .05 : fmod(y, 2) < 1 && fmod(x, 1.5) < .5 ? .2 : .72 - (x - c) * .015);
    box(pic, c - 2, c + 2, 34, 38, IRON, .55);
    box(pic, c - 2, c - 1, 34, 38, IRON, .95); box(pic, c - 1, c + 1, 31.5, 34, IRON, .7);
    box(pic, c - .5, c + .5, 25, 31.5, IRON, .6); box(pic, c, c + .5, 21.5, 25, IRON, .4);
}

// where the near quay ends
static double quay(double y) {
    return y < 153 ? 0 : y < 160 ? 83 + sin((y - 153) / 7 * G_PI / 2) * 2 : 85 - pow((y - 160) / 21, 1.1) * 31;
}

static void build(Picture *pic) {
    for (double x = 0; x < W; x += .5) for (double y = 125; y < SEINE; y += .5) put(pic, x, y, FAR, .95);
    for (int i = 0; i < 26; i++) { // roofs of the city behind
        double x0 = 48 + i * 5.4, tall = 8 * hash(i, 11) + (x0 > 140 ? 7 : 0) - fabs(x0 - 165) * .04, top = 125 - tall;
        EACH(x0, x0 + 6, half(top), 134) put(pic, x, y, FAR, y < top + 2 ? .22 : fmod(x, 1.5) < .5 && fmod(y, 2.5) < 1 ? .3
            : .72 + hash(i, 12) * .2);
        box(pic, x0 + 1, x0 + 2.5, half(top) - 1.5, half(top), FAR, .35);
    }
    build_tower(pic, 115);
    for (int i = 0; i < 24; i++)
        tree(pic, 66 + i * 5.2, 133 - hash(i, 21) * 3, 5.5 + hash(i, 22) * 2, 5 + hash(i, 23) * 2.5, 400 + i, LEAF);
    tree(pic, 170, 127, 9, 9, 430, LEAF); tree(pic, 155, 130, 7, 7, 431, LEAF);

    // the two banks
    chimney(pic, 217, 227, 81, 92); chimney(pic, 199, 206, 90, 98); chimney(pic, 184, 189, 93, 100);
    front(pic, 213, 230.5, 88, 84, 98, 95, 144, 6, 4.4, .56);
    front(pic, 181, 194, 98, 96, 106, 105, 141, 5, 4.4, .8); front(pic, 194, 213, 96, 97, 105, 106.5, 141, 5, 4.8, .5);
    chimney(pic, 12, 22, 62, 74); chimney(pic, 33, 42, 72, 88);
    front(pic, 0, 27, 68, 73, 82, 87, 148, 6, 6.8, .8); front(pic, 27, 48, 73, 86, 87, 98, 145, 6, 5.3, .5);
    box(pic, 26.5, 27, 88, 146, STONE, 1);
    limb(pic, 62, 146, 62, 126, 1.8, 1.2, 0); tree(pic, 62, 119, 12, 14, 440, LEAF);
    limb(pic, 205, 146, 205, 134, 1.5, 1, 0); tree(pic, 205, 127, 8.5, 10, 441, LEAF);

    // the river, then the bridge on two piers with three flat arches
    box(pic, 60, W, SEINE, PIC_H, LAKE, 0);
    static const double arches[] = { 89, 131.5, 174 };
    for (double x = 66; x < 204; x += .5) {
        double deck = 136 + pow((x - 131) / 68, 2) * 1.6;
        for (double y = half(deck); y < 156; y += .5) {
            double q = 9, side = 0;
            for (int i = 0; i < 3; i++) {
                double e = hypot((x + .25 - arches[i]) / 18, (MIN(y, 153) - 153) / 9.5);
                if (e < q) {
                    q = e; side = x - arches[i];
                }
            }
            if (q < 1) { if (q > .86 && y < 150) put(pic, x, y, STONE, .06); continue; } // the vault underneath
            double deep = y - deck, t = deep < .5 ? 1 : deep < 2.5 ? (fmod(x, 1.5) < .5 ? .2 : .74) : deep < 3 ? 1
                : deep < 4 ? .22 : .6 + masonry(x, y);
            if (deep > 4 && q < 1.12) t = .92 - .25 * (side > 0);
            if (y > 151) t -= .3;
            put(pic, x, y, STONE, t);
        }
    }
    for (int i = 0; i < 2; i++) {
        double c = 110.3 + i * 42.4;
        EACH(c - 2.5, c + 2.5, 137, 157) put(pic, x, y, STONE, y < 138 ? 1 : (x < c - 1 ? .9 : x < c + 1 ? .62
            : .25) - (y > 153 ? .3 : 0));
    }

    // right bank: a wall and a strip of quay
    for (double x = 192; x < W; x += .5) {
        double top = 139.5 + (x - 192) * .08, foot = 150 + (x - 192) * .11;
        for (double y = half(top); y < foot + 4; y += .5)
            put(pic, x, y, y < foot ? STONE : y < foot + 2.5 ? SAND : STONE, y < top + 1 ? 1 : y < top + 1.5 ? .2
                : y < foot ? .5 + masonry(x, y) : y < foot + 2.5 ? .85 : .08);
    }
    limb(pic, 223, 148, 223, 136, 2, 1.4, 0); tree(pic, 224, 127, 12, 13, 442, LEAF);

    // near bank: the wall under the street, ivy, and the paved quay
    for (double x = 0; x < 84; x += .5) {
        double top = 146 - x * .1, foot = 166 - x * .155;
        for (double y = half(top); y < foot; y += .5)
            put(pic, x, y, STONE, y < top + 1 ? 1 : y < top + 2 ? .75 : y < top + 2.5 ? .15
                : .5 + masonry(x, y) * 1.3 + (noise(x / 5, y / 4) - .5) * .25 - (y > foot - 2 ? .2 : 0));
    }
    for (double y = 153; y < PIC_H; y += .5) for (double x = 0; x < quay(y) + 1; x += .5) {
        if (y < 166 - x * .155) continue;
        double e = quay(y) - x, slab = fmod(x + y * 1.3, 9);
        put(pic, x, y, SAND, e < 1.5 ? 1 : e < 2 ? .4 : (slab < .5 || fmod(y, 5) < .5 ? .55
            : .8) + (noise(x / 6, y / 2) - .5) * .2);
    }
    // the drop to the water
    for (double x = 0; x < 86; x += .5)
        for (double y = 180; y > 154; y -= .5)
            if (mat_at(pic, x, y) == LAKE && mat_at(pic, x, y - 3) == SAND)
                put(pic, x, y, STONE, .12 + (fmod(x + y, 3) < .5 ? .15 : 0));
    for (int i = 0; i < 9; i++) tree(pic, 30 + i * 1.9, 159 - i * 1.1 + hash(i, 24) * 3, 3.2, 3.4, 450 + i, LEAF);
    limb(pic, 12, 174, 12, 134, 2.8, 2.2, 0); limb(pic, 12, 146, 4, 132, 1.4, .8, 0); limb(pic, 12, 144, 21, 131, 1.4, .8, 0);
    tree(pic, 12, 123, 14, 16, 443, LEAF);
    EACH(8, 17, 173, 175) put(pic, x, y, GRASS, .5 + speck(x, y) * .5);
    for (guint i = 0; i < G_N_ELEMENTS(lamps); i++) { // street lamps, smaller further off
        double x = lamps[i][0], y = lamps[i][1], foot = lamps[i][2], big = foot - y > 20 ? 1 : .5;
        box(pic, x, x + big, y + 1.5, foot, ROOF, .03);
        box(pic, x - .5, x + big + .5, foot - big * 2, foot, ROOF, .06);
        box(pic, x - big, x + big * 2, y - 2 * big, y + 1.5, WINDOW, .001);
        box(pic, x - big, x + big * 2, y - 2 * big - .5, y - 2 * big, ROOF, .03);
        if (big == 1) box(pic, x, x + 1, y - 3.5, y - 2.5, ROOF, .03);
    }
}

// A tour boat crosses now and then; the near quay hides it at the end of its trip.
static void draw_boat(Frame *f) {
    const Picture *pic = &f->art->picture;
    const Palette *pal = &f->art->palette;
    if (f->mood.storm > .3 || f->mood.fog > .5) return;
    int s = f->light[0], left = (232 - fmod(f->clock * 2.6 + 40, 330)) * 2, top = 313 + (int)round(sin(f->clock * 1.1) * .8);
    gboolean dark = s == NIGHT || f->dim[0];
    for (int v = 0; v < 30; v++) for (int u = 0; u < 84; u++) {
        guint32 c;
        if (v < 2) { if (u < 14 || u > 70) continue; c = pal->paints[s].stone[2]; } // roof
        else if (v < 12) {
            if (u < 11 || u > 73) continue;
            c = u % 7 < 2 || v < 3 ? pal->paints[s].stone[2] : dark ? 0xffcf6a : pal->paints[s].roof[0];
        } else if (v < 21) {
            if (u < (v - 12) * .9 || u > 83 - (v - 12) * .5) continue;
            c = v < 14 ? 0xffffff : v < 17 ? pal->paints[s].stone[2] : v < 19 ? pal->reds[s][1] : pal->reds[s][0];
            if (v < 14) c = blend(pal->paints[s].stone[2], foam_color(s), .7);
        } else { // reflection and wake
            if (u < 8 || u > 78 || hash(u / 4 + (int)(f->clock * 3), v) < .35) continue;
            c = v < 23 ? foam_color(s) : dark ? 0xffcf6a : pal->paints[s].stone[1];
            if (water(pic, left + u, top + v)) fleck(f, left + u, top + v, f->dim[0] && v < 23 ? dim(c) : c, v < 23 ? .6 : .3);
            continue;
        }
        if (f->dim[0] && c != 0xffcf6a) c = dim(c);
        if (water(pic, left + u, top + v)) fleck(f, left + u, top + v, frame_fog(f, c, left + u, top + v, .5), 1);
    }
}

static void draw_sparkle(Frame *f) { // on the tower, at night
    const Picture *pic = &f->art->picture;
    if (!after_dark(f)) return;
    for (int i = 0; i < 34; i++) {
        int beat = f->clock * 2.5 + hash(i, 701) * 9, y = 62 + hash(i, beat + 702) * 200,
            x = 230 + (hash(i, beat + 703) - .5) * 2 * iron_width(y / 2.0) * 2;
        if (pic->material[y][x] == IRON) {
            fleck(f, x, y, 0xffffff, 1); fleck(f, x + 1, y, 0xfff4cc, .5); fleck(f, x - 1, y, 0xfff4cc, .5);
        }
    }
}

static void animate(Frame *f) { draw_boat(f); draw_sparkle(f); }

static Point sun(double k) { // up on one side of the tower, down on the other
    return (Point){ 76 + 78 * k - 36 * sin(k * G_PI), 104 - 64 * sin(k * G_PI) };
}

const Scene paris = {
    .name = "paris",
    .horizon = SEINE, .shore = SEINE, .mist_row = 140, .fog_row = 134,
    .rings_top = 146, .rings_depth = 32,
    .mirror = MIRROR_CALM, .metal_glow = .26,
    .build = build, .sun = sun, .moon = moon_overhead,
    .animate = animate,
};
