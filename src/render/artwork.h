// A scene painted once for each kind of light, and what can be measured from it.
#pragma once
#include "scenes/scene.h"

typedef struct {
    const Scene *scene;
    int version; // goes up with every change of scene
    Picture picture;
    Palette palette;
    guint32 pixels[LIGHTS][PIC_ROWS][COLS];
    guint8 halo[LIGHTS + 1][PIC_ROWS][COLS]; // warm light from windows and lamps; the last one is for bad weather at night
    short water_from[PIC_ROWS], water_to[PIC_ROWS]; // where each row has water
    short skyline[COLS]; // the first row under the sky
} Artwork;

void artwork_load(Artwork *a, const Scene *scene); // does nothing if it is that scene already
