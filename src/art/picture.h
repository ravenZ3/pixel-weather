// A scene before it has colors: for each art pixel, what it is made of and how bright it is.
#pragma once
#include "art/layout.h"
#include "art/maths.h"

typedef enum {
    AIR, STONE, ROOF, ROCK, GRASS, WINDOW, FAR, HILL, WOOD, LAKE, FRONT, SAND, CLIFF, MEADOW, LEAF, FALL,
    RED, BLOOM, CAP, IRON, ROAD, AZURE, BUTTER, WORN, PLANK, MOSS, MATERIALS
} Material;

typedef struct {
    guint8 material[PIC_ROWS][COLS];
    float brightness[PIC_ROWS][COLS]; // 0 dark .. 1 light; for windows, which lamp it belongs to
} Picture;

// Drawing is done in layout units, in steps of a half: one art pixel. EACH visits every one in a box as `x` and `y`.
// The bounds are worked out first, so they may use an outer x or y.
typedef struct { double x0, x1, y0, y1; } Bounds;
#define EACH(...) \
    for (Bounds bounds_ = { __VA_ARGS__ }, *once_ = &bounds_; once_; once_ = NULL) \
        for (double y = bounds_.y0; y < bounds_.y1; y += .5) for (double x = bounds_.x0; x < bounds_.x1; x += .5)

static inline double half(double v) { return floor(v * 2) / 2; }
static inline double speck(double x, double y) { return hash((int)floor(x * 2), (int)floor(y * 2)) - .5; }
static inline double lerp(double x, double x0, double x1, double a, double b) { return mix(a, b, (x - x0) / (x1 - x0)); }

static inline void put(Picture *pic, double x, double y, int m, double t) {
    int i = floor(x * 2), j = floor(y * 2);
    if (i >= 0 && i < COLS && j >= 0 && j < PIC_ROWS) { pic->material[j][i] = m; pic->brightness[j][i] = CLAMP(t, 0, 1); }
}
static inline int mat_at(const Picture *pic, double x, double y) {
    int i = floor(x * 2), j = floor(y * 2);
    return i >= 0 && i < COLS && j >= 0 && j < PIC_ROWS ? pic->material[j][i] : AIR;
}
static inline void box(Picture *pic, double x0, double x1, double y0, double y1, int m, double t) {
    EACH(x0, x1, y0, y1) put(pic, x, y, m, t);
}

// These two take art pixels.
static inline gboolean open_sky(const Picture *pic, int x, int y) {
    return y >= 0 && y < SKY_H * 2 && x >= 0 && x < COLS && pic->material[y][x] == AIR;
}
static inline gboolean water(const Picture *pic, int x, int y) {
    return y >= 0 && y < PIC_ROWS && x >= 0 && x < COLS && pic->material[y][x] == LAKE;
}
