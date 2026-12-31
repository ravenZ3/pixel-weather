// One moment of the picture: what the weather is, where the sun stands, and the pixels being drawn.
// Scenes get it to draw whatever moves in them.
#pragma once
#include "render/artwork.h"
#include "render/sky.h"
#include "scenes/scene.h"
#include "weather/weather.h"

#define NO_INK 255 // nothing drawn over the picture here

struct Frame {
    const Scene *scene;
    const Artwork *art;
    const Sky *sky;

    double clock;         // seconds, drives everything that moves
    Mood mood;
    // Between two hours the picture is a mix of both: the second spreads over the first dot by dot.
    double blend;         // 0 all first, 1 all second
    Light light[2];
    gboolean dim[2];
    guint8 pick[4][4];    // which of the two a pixel shows
    float grain[4][4];    // dither thresholds
    Point sun, moon;

    guint32 *pixels;      // COLS x ROWS
    guint8 (*ink)[COLS];  // digits and chart, or NO_INK
    guint8 *touched;      // rows of the picture with something on them that moves
};

static inline gboolean after_dark(const Frame *f) { return f->light[0] == NIGHT || f->dim[0]; }

static inline guint32 frame_fog(const Frame *f, guint32 p, int x, int y, double grain) {
    if (f->mood.fog <= 0) return p;
    double a = floor(MIN(grid_at(f->sky->mist, x, y), 1) * f->mood.fog * 10 + grain) / 10 * .9;
    return a > 0 ? blend(p, 0xd3d9d4, MIN(a, .88)) : p;
}
// The light of sun, moon and lamps, on top of a finished pixel.
static inline guint32 frame_glow(const Frame *f, guint32 p, int x, int y, int i, double grain) {
    int sun = (f->sky->shine[i][y][x] + (int)(grain * 8)) >> 3;
    int lamp = (f->art->halo[f->dim[i] ? LIGHTS : f->light[i]][y][x] + (int)(grain * 8)) >> 3;
    if (sun) p = blend(p, f->sky->shine_color[i], sun / 32.0);
    if (lamp) p = blend(p, 0xffc25e, lamp / 32.0);
    return p;
}
// A pixel of water: fog, darkness and light go over it.
static inline void frame_water(Frame *f, int x, int y, int i, guint32 p) {
    double grain = f->grain[y & 3][x & 3];
    p = frame_fog(f, p, x, y, grain);
    f->pixels[y * COLS + x] = 0xff000000 | frame_glow(f, f->dim[i] ? dim(p) : p, x, y, i, grain);
}
// One pixel of something in the air, see-through by `a`; never over the digits.
static inline void fleck(Frame *f, int x, int y, guint32 c, double a) {
    if (x < 0 || x >= COLS || y < 0 || y >= PIC_ROWS || f->ink[y][x] != NO_INK || f->art->picture.material[y][x] == FRONT) return;
    f->touched[y] = TRUE;
    f->pixels[y * COLS + x] = 0xff000000 | blend(f->pixels[y * COLS + x], c, a);
}
