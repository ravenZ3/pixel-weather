#include "render/artwork.h"
#include <string.h>

// ---------- colors ----------

// The dark, middle and light color of every material under one kind of light. Most come straight from the palette,
// some are mixed.
static void mix_ramps(const Palette *pal, Light light, Ramp ramps[MATERIALS]) {
    const Paints *p = &pal->paints[light];
    const guint32 *leaves = pal->leaves[light], foam = foam_color(light);
    gboolean night = light == NIGHT;
    for (int k = 0; k < 3; k++) {
        ramps[STONE][k] = p->stone[k];
        ramps[ROOF][k] = p->roof[k];
        ramps[ROCK][k] = p->rock[k];
        ramps[GRASS][k] = p->grass[k];
        ramps[FAR][k] = p->far[k];
        ramps[HILL][k] = ramps[WOOD][k] = p->wood[k];
        ramps[LEAF][k] = leaves[k];
        ramps[RED][k] = pal->reds[light][k];
        ramps[BLOOM][k] = pal->blooms[light][k];
        ramps[IRON][k] = pal->metal[light][k];
        ramps[SAND][k] = blend(p->stone[k], p->rock[k], .45);
        ramps[CLIFF][k] = blend(p->rock[k], p->far[k], .5);
        ramps[MEADOW][k] = blend(leaves[k], p->far[k], .5);
        ramps[ROAD][k] = blend(grey(p->stone[k], .7), p->lake[0], k == 2 ? .3 : .42);
        ramps[AZURE][k] = times(blend(p->stone[k], 0xffffff, night ? 0 : .16), 0x9cc8f4);
        ramps[BUTTER][k] = times(blend(p->stone[k], 0xffffff, night ? 0 : .08), 0xffe08c);
        ramps[WORN][k] = blend(grey(p->stone[k], .72), foam, night ? 0 : k * .12); // old concrete
        ramps[PLANK][k] = blend(ramps[SAND][k], pal->reds[light][k], .3);          // sunburnt boards
        ramps[MOSS][k] = blend(p->grass[k], ramps[WORN][k], .5);
    }
    ramps[FALL][0] = blend(p->lake[0], p->lake[1], .55);
    ramps[FALL][1] = blend(p->lake[1], foam, .3);
    ramps[FALL][2] = blend(p->lake[1], foam, .85);
    ramps[CAP][0] = blend(p->far[1], foam, .3);
    ramps[CAP][1] = blend(p->far[2], foam, .62);
    ramps[CAP][2] = blend(p->far[2], foam, .95);
}

static double snowed_on(int m, double t, gboolean open_above) { // brightness before dithering, when snow lies on it
    if (m == STONE && open_above) return 1.2;
    if (m == ROOF) return t * .8 + .45;
    if (m == ROCK) return t > .42 ? t + .35 : t * .8;
    return t;
}
static double snowed_in(int m, double t) { // the same, after it
    if (m == CLIFF) return t > .5 ? MIN(t + .2, 1) : t * .9;
    if (m == SAND || m == ROAD) return t * .5 + .5;
    return t;
}

static guint32 window_color(const Paints *p, double lamp, int i, int j) {
    if (lamp < p->lit) return blend(0xffb43c, 0xffe79a, hash(i, j) * .5 + (lamp * 7 - floor(lamp * 7)) * .5);
    return lamp >= 1 ? blend(p->wood[0], p->lake[0], .5) : blend(p->stone[0], 0x05080f, .35);
}

// ---------- water ----------

static guint32 water_shade(const Paints *p, double brightness, double grain) { // in six steps
    return blend(p->lake[0], p->lake[1], floor(CLAMP(brightness, 0, .99) * 6 + grain * .8) / 6);
}

// The three kinds of mirror. `above` is the last row over this column that is not water; from there up is what gets mirrored.
static guint32 mirror_sea(const Artwork *a, Light light, int i, int j, int above) {
    const Picture *pic = &a->picture;
    double x = i / 2.0, y = j / 2.0, d = y - a->scene->horizon;
    double n = noise(x / (4 + d * .7), y / (.7 + d * .03)) * .6 + noise(x / 3, y / .6 + 9) * .4;
    guint32 c = water_shade(&a->palette.paints[light], .78 - d / 58 + (n - .5) * .8, bayer(i, j));
    int from = above - (j - above) * 1.3;
    if (from > 0 && pic->material[from][i] != AIR && pic->material[from][i] != LAKE && n < .62)
        c = blend(c, a->pixels[light][from][i], .42 * (1 - MIN((j - above) / 46.0, 1)));
    return c;
}
static guint32 mirror_calm(const Artwork *a, Light light, int i, int j, int above) {
    const Picture *pic = &a->picture;
    double x = i / 2.0, y = j / 2.0, d = y - a->scene->horizon;
    double n = noise(x / (7 + d * .2), y / (.8 + d * .012)) * .6 + noise(x / 3.5, y / .7 + 9) * .4;
    guint32 c = water_shade(&a->palette.paints[light], .86 - d / 52 + (n - .5) * .9, bayer(i, j));
    int from = above - 1 - (j - above) * 1.55;
    if (from > 0 && pic->material[from][i] != AIR && pic->material[from][i] != LAKE && n < .64) {
        gboolean bright = pic->material[from][i] == CAP || pic->material[from][i] == IRON;
        c = blend(c, a->pixels[light][from][i], bright ? .7 : .5);
    }
    return c;
}
static guint32 mirror_lake(const Artwork *a, Light light, int i, int j) {
    double x = i / 2.0, y = j / 2.0, shore = a->scene->shore;
    double n = noise(x / 14, y / 1.1) * .62 + noise(x / 4.5, y / .8 + 9) * .38;
    double streak = n > .6 ? .75 : n > .54 ? .55 : n > .46 ? .34 : .08;
    guint32 c = water_shade(&a->palette.paints[light], streak + .12 * (1 - (y - a->scene->horizon) / 38), bayer(i, j));
    int from = MAX(shore * 4 - 1 - j - (int)((y - shore) * 3.2), 120);
    if (y >= shore && a->picture.material[from][i] != AIR && n < .6) c = blend(c, a->pixels[light][from][i], .32);
    return c;
}

// ---------- painting ----------

static guint32 morning_mist(const Artwork *a, guint32 c, int i, int j) {
    double x = i / 2.0, y = j / 2.0;
    double thick = exp(-pow((y - a->scene->mist_row) / 7, 2)) * (.55 + fbm(x / 24, y / 4) * .8);
    if (thick <= .08) return c;
    return blend(c, a->palette.colors[DAWN].sky[7], MIN(.8, floor(thick * 8 + bayer(i, j) * .8) / 10));
}

static void paint(Artwork *a, Light light) {
    const Picture *pic = &a->picture;
    const Colors *colors = &a->palette.colors[light];
    const Paints *paints = &a->palette.paints[light];
    Ramp ramps[MATERIALS] = { 0 };
    int above[COLS] = { 0 }; // the last row over each column that is not water
    mix_ramps(&a->palette, light, ramps);
    for (int j = 0; j < PIC_ROWS; j++) for (int i = 0; i < COLS; i++) {
        int m = pic->material[j][i];
        double t = pic->brightness[j][i];
        guint32 c;
        if (m == AIR) c = colors->sky[7];
        else if (m == FRONT) c = colors->ink[0];
        else if (m == WINDOW) c = window_color(paints, t, i, j);
        else if (m == LAKE) {
            c = a->scene->mirror == MIRROR_SEA ? mirror_sea(a, light, i, j, above[i])
                : a->scene->mirror == MIRROR_CALM ? mirror_calm(a, light, i, j, above[i]) : mirror_lake(a, light, i, j);
        } else {
            gboolean open_above = j && pic->material[j - 1][i] != m && pic->material[j - 1][i] != WINDOW;
            if (light == SNOW) t = snowed_on(m, t, open_above);
            t = CLAMP(floor(t * 10 + bayer(i, j) * .7) / 10, 0, 1);
            if (light == SNOW) t = snowed_in(m, t);
            c = t < .5 ? blend(ramps[m][0], ramps[m][1], t * 2) : blend(ramps[m][1], ramps[m][2], t * 2 - 1);
        }
        if (m != LAKE) above[i] = j;
        gboolean misty = light == DAWN && m != FRONT && m != AIR && (m != LAKE || a->scene->mirror == MIRROR_LAKE);
        a->pixels[light][j][i] = misty ? morning_mist(a, c, i, j) : c;
    }
}

// ---------- halos ----------

static void blur(float *a, float *spare, int r) { // three box blurs come close to a round falloff
    for (int pass = 0; pass < 3; pass++) {
        for (int y = 0; y < PIC_ROWS; y++) {
            float sum = 0, *row = a + y * COLS;
            for (int x = -r; x < COLS; x++) {
                if (x + r < COLS) sum += row[x + r];
                if (x - r - 1 >= 0) sum -= row[x - r - 1];
                if (x >= 0) spare[y * COLS + x] = sum / (2 * r + 1);
            }
        }
        float sums[COLS] = { 0 };
        for (int y = -r; y < PIC_ROWS; y++) for (int x = 0; x < COLS; x++) {
            if (y + r < PIC_ROWS) sums[x] += spare[(y + r) * COLS + x];
            if (y - r - 1 >= 0) sums[x] -= spare[(y - r - 1) * COLS + x];
            if (y >= 0) a[y * COLS + x] = sums[x] / (2 * r + 1);
        }
    }
}

static void light_halo(Artwork *a, int light) { // a Light, or LIGHTS for bad weather at night
    static const double strength[LIGHTS + 1] = {
        [DAWN] = .35, [GOLDEN] = .3, [DUSK] = .7, [NIGHT] = 1, [STORM] = .8, [RAIN] = .6, [GRAY] = .3, [FOG] = .9, [SNOW] = .7,
        [LIGHTS] = 1
    };
    static float close[PIC_ROWS * COLS], wide[PIC_ROWS * COLS], spare[PIC_ROWS * COLS];
    const Picture *pic = &a->picture;
    memset(a->halo[light], 0, sizeof a->halo[light]);
    if (strength[light] <= 0) return;
    double lit = light == LIGHTS ? .6 : a->palette.paints[light].lit;
    for (int y = 0; y < PIC_ROWS; y++) for (int x = 0; x < COLS; x++) {
        double t = pic->brightness[y][x], v = 0;
        if (pic->material[y][x] == WINDOW && t < lit) v = t <= .01 ? 4 : 1; // a bare lamp is brighter than a window
        else if (pic->material[y][x] == IRON && (light == NIGHT || light == LIGHTS)) v = a->scene->metal_glow;
        close[y * COLS + x] = wide[y * COLS + x] = v;
    }
    if (a->scene->lamps) a->scene->lamps(close);
    blur(close, spare, 3);
    blur(wide, spare, 13);
    int above[COLS] = { 0 };
    for (int y = 0; y < PIC_ROWS; y++) for (int x = 0; x < COLS; x++) {
        int i = y * COLS + x, m = pic->material[y][x];
        double v = (close[i] * .34 + wide[i] * .95) * (m == IRON || m == WINDOW ? .45 : 1);
        if (m != LAKE) above[x] = y;
        else { // and again in the water
            int from = above[x] - (y - above[x]) * 1.55;
            if (from > 0) v += (close[from * COLS + x] * .35 + wide[from * COLS + x] * .95) * (1 - (y - above[x]) / 110.0);
        }
        a->halo[light][y][x] = CLAMP(v * strength[light], 0, .42) * 255;
    }
}

// ---------- the whole ----------

static void measure(Artwork *a) {
    for (int y = 0; y < PIC_ROWS; y++) {
        a->water_from[y] = COLS; a->water_to[y] = 0;
        for (int x = 0; x < COLS; x++) if (a->picture.material[y][x] == LAKE) {
            a->water_from[y] = MIN(a->water_from[y], x);
            a->water_to[y] = x + 1;
        }
    }
    for (int x = 0; x < COLS; x++) {
        int y = 0;
        while (y < PIC_ROWS - 1 && a->picture.material[y][x] == AIR) y++;
        a->skyline[x] = y;
    }
}

void artwork_load(Artwork *a, const Scene *scene) {
    if (a->scene == scene) return;
    a->scene = scene;
    a->version++;
    palette_reset(&a->palette);
    if (scene->tint) scene->tint(&a->palette);
    memset(&a->picture, 0, sizeof a->picture); // all AIR
    scene->build(&a->picture);
    measure(a);
    for (int light = 0; light < LIGHTS; light++) paint(a, light);
    for (int light = 0; light <= LIGHTS; light++) light_halo(a, light);
}
