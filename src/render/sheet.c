#include "render/sheet.h"
#include "art/maths.h"
#include <string.h>

#define CORNER 26 // radius, in art pixels

// how much of a pixel is inside the card
static double corner_cover(int x, int y) { return CLAMP(CORNER + .5 - hypot(CORNER - x - .5, CORNER - y - .5), 0, 1); }

static void draw_shadow(Sheet *s) {
    for (int y = 0; y < s->height; y++) for (int x = 0; x < s->width; x++) {
        double dx = MAX(MAX(24 - x / 2.0, x / 2.0 - (W - 5)), 0), dy = MAX(MAX(26 - y / 2.0, y / 2.0 - (H - 3)), 0);
        gboolean dark = s->edge && .62 * (1 - (hypot(dx, dy) - 12) / 10) > bayer(x, y);
        s->shadow[y * s->width + x] = dark ? 0x73000000 : 0;
    }
    memcpy(s->pixels, s->shadow, sizeof s->pixels);
}

static void round_corners(Sheet *s, int y, guint32 *to) { // of one row of the picture
    int from_edge = MIN(y, ROWS - 1 - y);
    if (!s->edge || from_edge >= CORNER) return;
    for (int x = 0; x < CORNER; x++) {
        int a = corner_cover(x, from_edge) * 255;
        for (int side = 0; side < 2; side++) {
            int at = side ? COLS - 1 - x : x;
            guint32 under = s->shadow[(y + s->edge) * s->width + s->edge + at], over = s->picture[y * COLS + at], mixed = 0;
            for (int b = 0; b < 32; b += 8) mixed |= (((over >> b & 255) * a + (under >> b & 255) * (255 - a)) / 255) << b;
            to[at] = mixed;
        }
    }
}

void sheet_draw(Sheet *s, Renderer *r, const View *v, gboolean shadow) {
    int edge = shadow ? EDGE : 0;
    gboolean all = !s->ready || s->edge != edge;
    if (all) {
        s->ready = TRUE;
        s->edge = edge;
        s->width = COLS + 2 * edge; s->height = ROWS + 2 * edge;
        draw_shadow(s);
    }
    renderer_draw(r, v, s->picture, s->fresh);
    for (int y = 0; y < ROWS; y++) if (all || s->fresh[y]) {
        guint32 *to = s->pixels + (y + edge) * s->width + edge;
        memcpy(to, s->picture + y * COLS, COLS * sizeof *to);
        round_corners(s, y, to);
    }
}

// ---------- the smaller copy ----------

void shrunk_resize(Shrunk *to, const Sheet *from, double z) {
    to->width = ceil(from->width * z - .001); to->height = ceil(from->height * z - .001);
    if (to->zoom == z && to->from_width == from->width) return;
    to->zoom = z; to->from_width = from->width;
    for (int x = 0; x < to->width; x++) {
        double left = x / z, right = MIN((x + 1) / z, from->width), done = 0;
        to->start[x] = left;
        for (int i = 0; i < TAPS; i++) {
            double before = done;
            done += CLAMP(MIN(right, to->start[x] + i + 1) - MAX(left, to->start[x] + i), 0, 1) / (right - left);
            to->part[x][i] = round(done * 256) - round(before * 256);
        }
    }
}

void shrunk_draw(Shrunk *to, const Sheet *from, int row0, int row1) {
    double z = to->zoom;
    if (z >= 1) {
        memcpy(to->pixels + row0 * to->width, from->pixels + row0 * from->width,
            (row1 - row0) * from->width * sizeof *to->pixels);
        return;
    }
    static guint16 sum[(SHEET_COLS + TAPS) * 4];
    for (int y = row0; y < row1; y++) {
        double top = y / z, end = MIN((y + 1) / z, from->height), done = 0;
        memset(sum, 0, sizeof sum);
        for (int j = top; j < end; j++) {
            double before = done;
            done += (MIN(end, j + 1) - MAX(top, j)) / (end - top);
            guint16 k = round(done * 256) - round(before * 256);
            const guint8 *restrict row = (const guint8 *)(from->pixels + j * from->width);
            for (int i = 0; i < from->width * 4; i++) sum[i] += row[i] * k;
        }
        guint8 *restrict out = (guint8 *)(to->pixels + y * to->width);
        for (int x = 0; x < to->width; x++) {
            const guint16 *s = sum + to->start[x] * 4, *k = to->part[x];
            for (int b = 0; b < 4; b++)
                out[x * 4 + b] = (s[b] * k[0] + s[4 + b] * k[1] + s[8 + b] * k[2] + s[12 + b] * k[3] + 32768u) >> 16;
        }
    }
}
