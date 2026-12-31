#include "render/renderer.h"
#include "render/effects.h"
#include "render/frame.h"
#include "render/water.h"
#include <string.h>

typedef struct { // what the still part depends on
    int hour, roll, revision, version, cloud_beat;
    char text[8], before[8];
} Key;

struct Renderer {
    Artwork art;
    Sky sky;
    Ink ink;
    Key key;
    guint32 still[ROWS * COLS];  // everything but water and what moves over it
    guint8 touched[PIC_ROWS];    // rows of the last picture with something that moved
};

Renderer *renderer_new(void) {
    Renderer *r = g_new0(Renderer, 1);
    sky_init(&r->sky);
    return r;
}
void renderer_set_scene(Renderer *r, const Scene *scene) { artwork_load(&r->art, scene); }
const guint32 *renderer_inks(const Renderer *r, Light light) { return r->art.palette.colors[light].ink; }

// ---------- the hour on screen ----------

static Mood mix_moods(Mood a, Mood b, double t) {
    return (Mood){
        mix(a.rain, b.rain, t), mix(a.snow, b.snow, t), mix(a.storm, b.storm, t),
        mix(a.fog, b.fog, t), mix(a.cover, b.cover, t), mix(a.night, b.night, t),
    };
}

static void look_at(Frame *f, const Forecast *day, double hour) {
    int first = CLAMP((int)floor(hour), 0, 23), second = MIN(first + 1, 23);
    f->blend = hour - first;
    f->light[0] = light_at(day, first); f->light[1] = light_at(day, second);
    f->dim[0] = dimmed_at(day, first); f->dim[1] = dimmed_at(day, second);
    f->mood = mix_moods(mood_at(day, first), mood_at(day, second), f->blend);
    double light = MAX(day->sunset - day->sunrise, 1), dark = MAX(24 - (day->sunset - day->sunrise), 1);
    f->sun = f->scene->sun(CLAMP((hour - day->sunrise) / light, -.15, 1.15));
    f->moon = f->scene->moon(CLAMP((hour > day->sunset ? hour - day->sunset : hour + 24 - day->sunset) / dark, 0, 1));
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
        f->grain[y][x] = bayer(x, y);
        f->pick[y][x] = f->blend > 0 && bayer(x + 1, y + 2) < f->blend;
    }
}

static double cloud_rate(const Frame *f) { // how often clouds visibly move, per second
    if (f->mood.fog > 0 || f->mood.storm > 0) return 3;
    if (f->light[0] >= STORM || f->light[1] >= STORM) return 2.5;
    return f->mood.cover >= .15 ? .8 : 0;
}

// ---------- the still part ----------

static guint32 land_pixel(Renderer *r, const Frame *f, int x, int y, int i, guint32 sky_row) {
    const Picture *pic = &r->art.picture;
    int m = pic->material[y][x];
    Light light = f->light[i];
    double grain = f->grain[y & 3][x & 3];
    if (f->dim[i] && m == WINDOW && pic->brightness[y][x] < .6) { // a lamp is on
        guint32 p = frame_fog(f, 0xffcf6a, x, y, grain);
        return f->mood.fog > .5 ? blend(p, 0x59646f, .25) : p;
    }
    guint32 p;
    if (f->dim[i] && m == IRON) p = frame_fog(f, r->art.pixels[NIGHT][y][x], x, y, grain); // floodlit in any weather
    else {
        p = m == AIR ? sky_pixel(&r->sky, f, light, x, y, grain, sky_row) : r->art.pixels[light][y][x];
        p = frame_fog(f, p, x, y, grain);
        if (f->dim[i]) p = dim(p);
    }
    return frame_glow(f, p, x, y, i, grain);
}

static void draw_still(Renderer *r, const Frame *f, const View *v) {
    const Picture *pic = &r->art.picture;
    sky_prepare(&r->sky, f, v->hour);
    dial_draw(r->ink, v->digits, v->forecast, v->hour);
    for (int y = 0; y < ROWS; y++) {
        guint32 rows[2][4]; // the plain sky gradient of this row for each dither step
        for (int i = 0; i < 2; i++) for (int g = 0; g < 4; g++) {
            const guint32 *sky = r->art.palette.colors[f->light[i]].sky;
            int n = MIN(14, (int)(y / 16.0 + f->grain[y & 3][g]));
            rows[i][g] = n & 1 ? blend(sky[n / 2], sky[MIN(7, n / 2 + 1)], .5) : sky[n / 2];
        }
        for (int x = 0; x < COLS; x++) {
            int i = f->pick[y & 3][x & 3], over = r->ink[y][x];
            const guint32 *ink = r->art.palette.colors[f->light[i]].ink;
            guint32 p;
            if (over != NO_INK) p = ink[over];
            else if (y >= PIC_ROWS || pic->material[y][x] == FRONT) p = f->dim[i] ? dim(ink[0]) : ink[0];
            else if (pic->material[y][x] == LAKE || pic->material[y][x] == FALL) p = 0; // comes with the moving part
            else p = land_pixel(r, f, x, y, i, rows[i][x & 3]);
            r->still[y * COLS + x] = 0xff000000 | p;
        }
    }
}

static gboolean outdated(Renderer *r, const Frame *f, const View *v) {
    Key key;
    memset(&key, 0, sizeof key);
    key.hour = round(v->hour * 10000);
    key.roll = round(v->digits->roll * 1000);
    key.revision = v->revision;
    key.version = r->art.version;
    key.cloud_beat = v->clock * cloud_rate(f);
    g_strlcpy(key.text, v->digits->text, sizeof key.text);
    g_strlcpy(key.before, v->digits->before, sizeof key.before);
    if (!memcmp(&key, &r->key, sizeof key)) return FALSE;
    r->key = key;
    return TRUE;
}

// ---------- the whole ----------

static void draw_moving(Frame *f) {
    const Scene *s = f->scene;
    if (s->water) s->water(f); else water_draw(f);
    if (s->animate) s->animate(f);
    draw_stars(f);
    draw_birds(f);
    if (s->animate_over) s->animate_over(f);
    draw_lightning(f);
    draw_rain(f);
    draw_snow(f);
}

void renderer_draw(Renderer *r, const View *v, guint32 *out, guint8 fresh[ROWS]) {
    Frame f = {
        .scene = r->art.scene, .art = &r->art, .sky = &r->sky, .clock = v->clock,
        .pixels = out, .ink = r->ink, .touched = r->touched,
    };
    look_at(&f, v->forecast, v->hour);
    gboolean all = outdated(r, &f, v);
    if (all) draw_still(r, &f, v);
    memset(fresh, all, ROWS);
    for (int y = 0; y < PIC_ROWS; y++) fresh[y] |= r->touched[y]; // rid of what moved there before
    for (int y = 0; y < ROWS; y++) if (fresh[y]) memcpy(out + y * COLS, r->still + y * COLS, COLS * sizeof *out);
    memset(r->touched, FALSE, sizeof r->touched);
    draw_moving(&f);
    for (int y = 0; y < PIC_ROWS; y++) fresh[y] |= r->touched[y];
}
