// The forecast and place search of open-meteo.com: which addresses to ask, and how to read the answers.
#pragma once
#include "weather/place.h"
#include "weather/weather.h"

char *forecast_url(double lat, double lon);
// the answer with the place written into it, for the cache; NULL if it is no answer
char *forecast_tag(const char *json, double lat, double lon);
gboolean forecast_read(Forecast *f, const char *tagged, double lat, double lon); // fails if it is for another place or day

typedef enum { PLACE_FOUND, PLACE_UNKNOWN, PLACE_UNREACHABLE } PlaceAnswer;
char *place_url(const char *query);
PlaceAnswer place_read(Place *p, char **country, const char *json); // free p->name and country if found
