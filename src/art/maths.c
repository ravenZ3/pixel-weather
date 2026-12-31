#include "art/maths.h"

void noise_row(float *out, int from, int to, double x0, double step, double y) {
    int iy = floor(y);
    double fy = smooth(y - iy);
    for (int i = from; i < to;) {
        double u = x0 + i * step;
        int ix = floor(u), end = MIN(to, i + (int)ceil((ix + 1 - u) / step));
        float a = mix(hash(ix, iy), hash(ix, iy + 1), fy), b = mix(hash(ix + 1, iy), hash(ix + 1, iy + 1), fy) - a, f = u - ix,
            by = step;
        if (end <= i) end = i + 1;
        for (int k = 0; k < end - i; k++) { float v = f + k * by; out[i + k] = a + b * (v * v * (3 - 2 * v)); }
        i = end;
    }
}
