#pragma once
#include <glib.h>

typedef struct {
    char *name;
    double lat, lon;
    gboolean known; // all three are there
} Place;
