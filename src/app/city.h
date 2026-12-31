// Looks up a city by name and writes it into the settings.
#pragma once
#include <glib.h>

typedef enum { CITY_SAVED, CITY_UNKNOWN, CITY_FAILED } CityResult;
typedef void (*CityAnswered)(const char *query, const char *answer, gpointer data);

// in the background; pass the answer to city_save if it is still wanted
void city_ask(const char *query, CityAnswered done, gpointer data);
CityResult city_save(const char *query, const char *answer);
CityResult city_find(const char *query);                            // both, and waits
