// A day's forecast and what it means for the picture. Knows nothing about networks, files or drawing.
#pragma once
#include <glib.h>

typedef struct { double temp; int code; } Hour; // Celsius, WMO weather code

typedef struct {
    Hour hours[24];
    double sunrise, sunset; // in hours
    int utc_offset;         // seconds
    int day;                // day of year it is for, -1 before the first one
    gboolean known;
} Forecast;

typedef struct { double rain, snow, storm, fog, cover, night; } Mood; // each 0..1

// Kinds of light. Every scene is painted once for each. From STORM on the sky is a lid of cloud.
typedef enum { DAWN, MORNING, NOON, GOLDEN, DUSK, NIGHT, STORM, RAIN, GRAY, FOG, SNOW, LIGHTS } Light;

#define NO_FORECAST ((Forecast){ .sunrise = 6.5, .sunset = 18, .day = -1 })

int hour_now(const Forecast *f);            // at the place, not here
int day_now(const Forecast *f);
Mood mood_at(const Forecast *f, int hour);
Light light_at(const Forecast *f, int hour);
gboolean dimmed_at(const Forecast *f, int hour); // bad weather at night: the daytime picture, darkened
const char *describe(const Forecast *f, int hour);
void clock_text(char *out, size_t n, double hour, gboolean minutes, gboolean clock24);
