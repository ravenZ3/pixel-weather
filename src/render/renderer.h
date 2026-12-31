// Draws the card, without its text, for any hour and moment.
#pragma once
#include "render/dial.h"
#include "scenes/scene.h"
#include "weather/weather.h"

typedef struct Renderer Renderer;

typedef struct {
    const Forecast *forecast;
    const Digits *digits;
    double hour;  // on screen; may be between two
    double clock; // seconds
    int revision; // different whenever forecast or settings changed
} View;

Renderer *renderer_new(void);
void renderer_set_scene(Renderer *r, const Scene *scene);
const guint32 *renderer_inks(const Renderer *r, Light light); // the four colors of digits, chart and text

// `out`, COLS x ROWS, still holds the last picture. Marks the rows that are new.
void renderer_draw(Renderer *r, const View *v, guint32 *out, guint8 fresh[ROWS]);
