// Interpolation, repeatable randomness and dithering. Inline: these run for every pixel.
#pragma once
#include <glib.h>
#include <math.h>

typedef struct { double x, y; } Point;

static inline double mix(double a, double b, double t) { return a + (b - a) * t; }
static inline double smooth(double t) { t = CLAMP(t, 0, 1); return t * t * (3 - 2 * t); }

static inline double hash(int x, int y) { // 0..1, always the same for the same numbers
    guint32 n = (guint32)x * 374761393u + (guint32)y * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return ((n ^ (n >> 16)) & 0xffff) / 65536.0;
}
static inline double noise(double x, double y) { // hash, smoothly joined up
    int ix = floor(x), iy = floor(y);
    double fx = smooth(x - ix), fy = smooth(y - iy);
    return mix(mix(hash(ix, iy), hash(ix + 1, iy), fx), mix(hash(ix, iy + 1), hash(ix + 1, iy + 1), fx), fy);
}
static inline double fbm(double x, double y) {
    return noise(x, y) * .55 + noise(x * 2.1, y * 2.1) * .3 + noise(x * 4.3, y * 4.3) * .15;
}

static inline double bayer(int x, int y) { // the dither threshold of an art pixel, 0..1
    static const int m[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    return (m[y & 3][x & 3] + .5) / 16;
}

// noise(x0 + i * step, y) for i in from..to
void noise_row(float *out, int from, int to, double x0, double step, double y);
