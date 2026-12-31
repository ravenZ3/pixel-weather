// The temperature in big digits, and the chart of the day under the picture.
#pragma once
#include "art/layout.h"
#include "weather/weather.h"

typedef struct {
    char text[8], before[8]; // what is shown, and what it rolls away from
    double roll;             // 0..1 progress of the change
} Digits;

typedef guint8 Ink[ROWS][COLS]; // for each pixel one of the four inks of the light, or NO_INK

void digits_show(Digits *d, const char *text);
void dial_draw(Ink ink, const Digits *d, const Forecast *f, double hour);
