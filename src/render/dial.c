#include "render/dial.h"
#include "art/maths.h"
#include "render/frame.h"
#include <string.h>

enum { INK_PANEL, INK_TO_COME, INK_GONE, INK_BRIGHT }; // the four inks of a light

// ---------- digits: thick strokes with round ends ----------

typedef struct { gint8 x, y; } Pen;
#define UP { -1, 0 } // lift the pen
#define STOP { -2, 0 }
#define MINUS 10
static const Pen glyphs[11][26] = {
    { {4,0},{15,0},{19,4},{19,41},{15,45},{4,45},{0,41},{0,4},{4,0},UP,{9,19},{9,26},STOP },
    { {3,8},{10,1},{10,45},UP,{0,45},{20,45},STOP },
    { {0,8},{0,4},{4,0},{15,0},{19,4},{19,16},{0,41},{0,45},{19,45},STOP },
    { {0,4},{4,0},{15,0},{19,4},{19,18},{15,22},{7,22},UP,{15,22},{19,26},{19,41},{15,45},{4,45},{0,41},STOP },
    { {12,0},{0,31},{20,31},UP,{14,20},{14,45},STOP },
    { {18,0},{1,0},{0,20},{14,20},{19,25},{19,40},{14,45},{4,45},{0,41},STOP },
    { {16,0},{5,0},{0,5},{0,41},{4,45},{15,45},{19,41},{19,24},{15,20},{0,20},STOP },
    { {0,4},{0,0},{19,0},{19,7},{7,45},STOP },
    { {4,21},{0,17},{0,4},{4,0},{15,0},{19,4},{19,17},{15,21},{4,21},{0,25},{0,41},{4,45},{15,45},{19,41},{19,25},{15,21},STOP },
    { {19,21},{4,21},{0,17},{0,4},{4,0},{15,0},{19,4},{19,40},{14,45},{3,45},STOP },
    [MINUS] = { {3,24},{17,24},STOP },
};
#define GLYPH_W 66 // bitmaps start 5 units left of and above the strokes
#define GLYPH_H 112
static guint8 bitmap[11][GLYPH_H][GLYPH_W];

static double to_stroke(double x, double y, Pen a, Pen b) { // distance
    double dx = b.x - a.x, dy = b.y - a.y, t = ((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy);
    t = CLAMP(t, 0, 1);
    return hypot(x - a.x - t * dx, y - a.y - t * dy);
}
static gboolean in_glyph(int g, double x, double y) {
    const Pen *p = glyphs[g];
    if (g == 0 && hypot(x - 9.5, MAX(0, fabs(y - 22.5) - 3)) < 2.9) return TRUE; // the dot in the zero
    for (int i = 0; p[i + 1].x != -2; i++) {
        if (p[i].x < 0 || p[i + 1].x < 0 || (g == 0 && i > 9)) continue;
        if (to_stroke(x, y, p[i], p[i + 1]) < 3.9) return TRUE;
    }
    return FALSE;
}
static void cast_glyphs(void) { // once
    static gboolean done;
    if (done) return;
    done = TRUE;
    for (int g = 0; g < 11; g++) for (int y = 0; y < GLYPH_H; y++) for (int x = 0; x < GLYPH_W; x++)
        bitmap[g][y][x] = in_glyph(g, x / 2.0 - 5, y / 2.0 - 5);
}

static void draw_glyph(Ink ink, char c, int left, double shift) {
    int g = c == '-' ? MINUS : c - '0', x0 = (left - 5) * 2, y0 = (int)round((13 + shift) * 2);
    if (g < 0 || g > MINUS) return;
    for (int pass = 0; pass < 2; pass++) { // shadow, then the digit
        int off = pass ? 0 : 4;
        for (int j = 0; j < GLYPH_H; j++) for (int i = 0; i < GLYPH_W; i++) {
            int x = x0 + i + off, y = y0 + j + off;
            if (!bitmap[g][j][i] || x < 0 || x >= COLS || y < 16 || y >= 148) continue;
            double edge = MIN((y - 16) / 16.0, (147 - y) / 16.0); // rolls in and out through a dithered slot
            if (shift == 0 || edge >= bayer(x, y)) ink[y][x] = pass ? INK_BRIGHT : INK_PANEL;
        }
    }
}
static void draw_degree_sign(Ink ink) {
    for (int pass = 0; pass < 2; pass++) for (int y = -20; y <= 20; y++) for (int x = -20; x <= 20; x++) {
        double d = hypot(x, y);
        int off = pass ? 0 : 4;
        if (d < 19.3 && d > 8.6) ink[46 + y + off][414 + x + off] = pass ? INK_BRIGHT : INK_PANEL;
    }
}
static void draw_digits(Ink ink, const Digits *d) {
    if (!d->text[0]) return;
    int n = strlen(d->text), m = strlen(d->before);
    double p = smooth(d->roll);
    for (int i = 0; i < 4; i++) { // from the right
        char was = i < m ? d->before[m - 1 - i] : 0, is = i < n ? d->text[n - 1 - i] : 0;
        int left = 170 - i * 33;
        if (was == is || p >= 1) { if (is) draw_glyph(ink, is, left, 0); continue; }
        if (was) draw_glyph(ink, was, left, -p * 62);
        if (is) draw_glyph(ink, is, left, (1 - p) * 62);
    }
    draw_degree_sign(ink);
}

void digits_show(Digits *d, const char *text) {
    if (!strcmp(text, d->text)) return;
    memcpy(d->before, d->text, sizeof d->before);
    g_strlcpy(d->text, text, sizeof d->text);
    d->roll = d->before[0] ? 0 : 1;
}

// ---------- the chart of the day ----------

static void draw_bars(Ink ink, const Forecast *f, double hour) {
    double lo = 1e9, hi = -1e9;
    for (int i = 0; i < 24; i++) { lo = MIN(lo, f->hours[i].temp); hi = MAX(hi, f->hours[i].temp); }
    for (int i = 0; i < 24; i++) {
        double tall = f->known ? 5 + 18 * (f->hours[i].temp - lo) / MAX(hi - lo, 4) : 5;
        int x0 = round((CHART_X + i * CHART_STEP) * 2), h = round(2 * tall * smooth((fabs(i - hour) - .55) / 1.3)),
            top = CHART_Y * 2 - h;
        Mood m = mood_at(f, i);
        gboolean wet = m.rain || m.snow; // drawn dotted
        for (int y = top; y < CHART_Y * 2; y++) for (int x = x0; x < x0 + 10; x++) {
            if (h > 4 && y == top && (x == x0 || x == x0 + 9)) continue;
            if (!wet || ((x / 2 + y / 2) & 1)) ink[y][x] = i < hour ? INK_GONE : INK_TO_COME;
        }
    }
}

// Little signs for the weather. Is this point, from the middle of the sign in layout units, part of it?
static gboolean in_flake(double x, double y) { // six arms with barbs
    double d = hypot(x, y), a = atan2(y, x), arm = G_PI / 3, k = a - arm * round(a / arm), u = d * cos(k), v = fabs(d * sin(k));
    return u < 9.5 && (v < .6 || (u > 4 && fabs(u - 5.2 - v) < .55 && v < 2.8) || (u > 7 && fabs(u - 7.4 - v) < .5 && v < 1.6));
}
static gboolean in_bolt(double x, double y) {
    return (y > -11 && y < 1.6 && x > -5 - y * .45 && x < 2.6 - y * .45)
        || (y > -1.6 && y < 11 && x > .5 - (y + 1.5) * .55 && x < 7 - (y + 1.5) * .9);
}
static gboolean in_drop(double x, double y) {
    return y > -1 ? hypot(x, y - 1) < 7.4 : fabs(x) < 7.4 * pow((y + 11.5) / 10.5, 1.15) && y > -11.5;
}
static gboolean in_fog(double x, double y) { // four wavy lines
    double k = y + 6 - .9 * sin(x * .55), row = round(k / 4);
    return row >= 0 && row <= 3 && fabs(k - row * 4) < .95
        && fabs(x + (fmod(row, 2) ? 1.5 : -1)) < 8.5 - (row == 0 || row == 3 ? 2.5 : 0);
}
static gboolean in_cloud(double x, double y) {
    return y <= 5 && (hypot(x + 5, y - 1) < 4.6 || hypot(x - 5, y - 1) < 4.6 || hypot(x, y + 2) < 6.2 || (y > 1 && fabs(x) < 5));
}
static gboolean in_crescent(double x, double y) { return hypot(x, y) < 8.6 && hypot(x - 4, y + 3) > 7.4; }
static gboolean in_sun(double x, double y) { return hypot(x, y) < 8.6; }

static void draw_sign(Ink ink, const Forecast *f, double hour) { // stands where the bars make room
    Mood m = mood_at(f, CLAMP((int)round(hour), 0, 23));
    gboolean (*in_sign)(double, double) = m.snow ? in_flake : m.storm ? in_bolt : m.rain ? in_drop : m.fog > 0 ? in_fog
        : m.cover >= 1 ? in_cloud : m.night ? in_crescent : in_sun;
    int cx = round((CHART_X + 2.5 + hour * CHART_STEP) * 2), cy = (CHART_Y - 15) * 2 + 1;
    for (int j = -24; j <= 20; j++) for (int i = -24; i <= 24; i++)
        if (cx + i >= 0 && cx + i < COLS && in_sign(i / 2.0, j / 2.0)) ink[cy + j][cx + i] = INK_BRIGHT;
}

void dial_draw(Ink ink, const Digits *d, const Forecast *f, double hour) {
    cast_glyphs();
    memset(ink, NO_INK, sizeof(Ink));
    draw_digits(ink, d);
    draw_bars(ink, f, hour);
    draw_sign(ink, f, hour);
}
