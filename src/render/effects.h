// What moves in every scene. Each draws nothing if the weather does not call for it.
#pragma once
#include "render/frame.h"

void draw_stars(Frame *f);
void draw_birds(Frame *f);
void draw_lightning(Frame *f);
void draw_rain(Frame *f);
void draw_snow(Frame *f);
