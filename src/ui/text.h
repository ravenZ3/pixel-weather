// The words on the card.
#pragma once
#include "app/model.h"
#include <gtk/gtk.h>

#define TEXT_TOP_H 30 // height of place and weather, from layout row 10
#define TEXT_TOP_W 116

void text_draw(cairo_t *cr, const Model *m, double zoom); // in layout units, from the card's corner
