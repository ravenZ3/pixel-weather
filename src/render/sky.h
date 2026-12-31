// Clouds, fog, and the light around sun and moon.
#pragma once
#include "art/layout.h"
#include "art/maths.h"
#include "scenes/scene.h"

#define CELL 6 // soft things are computed on a coarse grid of this many pixels, and interpolated
typedef float Grid[PIC_ROWS / CELL + 2][COLS / CELL + 2];

typedef struct {
    float cloud[SKY_H * 2][COLS]; // 0 none, else how lit, up to 1
    double cloud_cover, cloud_drift; // what they were drawn for
    Grid lid;  // the closed cover of cloud in bad weather
    Grid mist;
    guint8 shine[2][PIC_ROWS][COLS]; // light around the sun or moon, for each of the frame's two hours
    guint32 shine_color[2];
    double shine_for[2][5];
    guint8 bare[PIC_ROWS][COLS]; // night sky where a star may show
} Sky;

static inline double grid_at(const Grid g, int x, int y) {
    int i = x / CELL, j = y / CELL;
    double fx = (x % CELL) / (double)CELL, fy = (y % CELL) / (double)CELL;
    return mix(mix(g[j][i], g[j][i + 1], fx), mix(g[j + 1][i], g[j + 1][i + 1], fx), fy);
}

void sky_init(Sky *s);
void sky_prepare(Sky *s, const Frame *f, double hour); // before the pixels of a frame
// A pixel of open sky. `row` is the plain color of the sky at that height.
guint32 sky_pixel(Sky *s, const Frame *f, Light light, int x, int y, double grain, guint32 row);
