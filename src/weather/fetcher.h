// Keeps the forecast of a place fresh: asks for it, remembers it on disk, and says when a new one is there.
#pragma once
#include "weather/place.h"
#include "weather/weather.h"

typedef struct {
    const Place *place;  // may change at any time
    Forecast *forecast;  // filled in when an answer comes
    void (*arrived)(gpointer data);
    gpointer data;
    // For its own use.
    double lat, lon; // what was asked for
    gint64 fetched, tried;
    gboolean busy;
} Fetcher;

void fetcher_restart(Fetcher *f); // the place may be another: take what is on disk, if it still holds
void fetcher_ask(Fetcher *f);
void fetcher_check(Fetcher *f);   // call now and then: asks if the forecast has grown old
