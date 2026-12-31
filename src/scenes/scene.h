// What a scene is. The rest of the program only knows scenes through this form, so a new one is
// a file that fills it in, plus its name in scenes.c.
#pragma once
#include "art/palette.h"
#include "art/picture.h"

typedef struct Frame Frame; // see render/frame.h

typedef enum {
    MIRROR_LAKE, // far shore upside down, under streaks of light
    MIRROR_CALM, // everything stands on its own reflection
    MIRROR_SEA,  // open sea: darker toward us
} Mirror;

typedef struct {
    const char *name;
    const char *old_name; // still understood in the settings; may be NULL

    // Rows of the picture, in layout units.
    double horizon;    // the top row of water
    double shore;      // where the water meets the land in front
    double mist_row;   // where mist lies at sunrise
    double fog_row;    // where fog is thickest
    double rings_top, rings_depth; // where rain makes rings on the water; no depth, no rings

    Mirror mirror;
    double metal_glow; // how brightly metal is floodlit at night

    void (*build)(Picture *pic);       // draw everything that stands still
    Point (*sun)(double k);            // k: 0 at sunrise, 1 at sunset
    Point (*moon)(double k);           // k: 0 at sunset, 1 at sunrise

    // The rest may be NULL.
    void (*tint)(Palette *p);          // change the common colors
    void (*lamps)(float *light);       // extra lamps, PIC_ROWS x COLS, for the halos at night
    void (*water)(Frame *f);           // instead of the still water
    void (*animate)(Frame *f);         // what moves in the picture
    void (*animate_over)(Frame *f);    // the same, but over stars and birds
} Scene;

const Scene *scene_named(const char *name); // the default one if there is no such scene
const Scene *scene_at(guint i);             // NULL past the last one

Point moon_overhead(double k); // a path that suits most scenes
