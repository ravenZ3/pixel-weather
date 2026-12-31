// Every color of a scene, for each kind of light.
#pragma once
#include "weather/weather.h"

typedef guint32 Ramp[3]; // 0xRRGGBB: dark, middle, light

typedef struct {
    guint32 ink[4];   // panel, hours to come, hours gone, digits and text
    guint32 sky[8];   // top to horizon; from STORM on, dark to light cloud
    guint32 cloud[2]; // shaded, lit
} Colors;

typedef struct {
    Ramp stone, roof, rock, grass, far, wood;
    guint32 lake[2], glint;
    double lit; // share of the windows with a light on
} Paints;

typedef struct {
    Colors colors[LIGHTS];
    Paints paints[LIGHTS];
    Ramp leaves[LIGHTS]; // trees that turn with the light
    Ramp reds[LIGHTS];   // painted wood
    Ramp blooms[LIGHTS]; // cherry blossom
    Ramp metal[LIGHTS];  // iron, or gilded steel
} Palette;

void palette_reset(Palette *p); // the colors every scene starts from

static inline guint32 blend(guint32 a, guint32 b, double t) { // red and blue together, then green
    guint32 k = t * 256, rb = ((a & 0xff00ff) * (256 - k) + (b & 0xff00ff) * k) >> 8 & 0xff00ff;
    return rb | (((a & 0xff00) * (256 - k) + (b & 0xff00) * k) >> 8 & 0xff00);
}
static inline guint32 dim(guint32 c) { // moonless blue
    guint32 r = (c >> 16 & 255) * .27 + 4, g = (c >> 8 & 255) * .36 + 7, b = (c & 255) * .52 + 16;
    return r << 16 | g << 8 | b;
}
guint32 times(guint32 a, guint32 b);  // multiplied, as if painted over
guint32 grey(guint32 c, double k);    // k: how much of the color goes
guint32 foam_color(Light s);
