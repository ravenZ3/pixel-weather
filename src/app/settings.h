// ~/.config/pixel-weather.conf
#pragma once
#include "scenes/scene.h"
#include "weather/place.h"

typedef struct {
    Place place;
    char *wanted;        // a city that has not been looked up yet, or NULL
    const Scene *scene;
    char *corner;        // such as "bottom-right"
    int margin;
    gboolean placed;     // dragged somewhere; then x and y count instead of the corner
    int x, y;
    int size;            // percent; 0 means full size
    int pixel;           // screen pixels per art pixel; 0 means choose
    gboolean fahrenheit, clock24;
} Settings;

void settings_load(Settings *s); // over whatever is in there already
void settings_save_position(int x, int y);
char *settings_save_place(const char *query, const Place *p, GError **error); // returns the path of the file, or NULL
