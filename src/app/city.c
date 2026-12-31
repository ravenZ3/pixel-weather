#include "app/city.h"
#include "app/settings.h"
#include "weather/download.h"
#include "weather/open_meteo.h"

CityResult city_save(const char *query, const char *answer) {
    Place place = { 0 };
    char *country = NULL;
    switch (place_read(&place, &country, answer)) {
    case PLACE_UNREACHABLE:
        g_printerr("Could not reach the place search. Is curl installed and the network up?\n");
        return CITY_FAILED;
    case PLACE_UNKNOWN:
        g_printerr("No place called \"%s\" found.\n", query);
        return CITY_UNKNOWN;
    case PLACE_FOUND:
        break;
    }
    GError *error = NULL;
    char *path = settings_save_place(query, &place, &error);
    if (path) g_print("Showing %s, %s. Saved in %s\n", place.name, country, path);
    else { g_printerr("%s\n", error->message); g_error_free(error); }
    CityResult result = path ? CITY_SAVED : CITY_FAILED;
    g_free(path); g_free(place.name); g_free(country);
    return result;
}

CityResult city_find(const char *query) {
    char *url = place_url(query), *answer = download_now(url);
    CityResult result = city_save(query, answer);
    g_free(url); g_free(answer);
    return result;
}

typedef struct { char *query; CityAnswered done; gpointer data; } Search;

static void answered(const char *text, gpointer search) {
    Search *s = search;
    s->done(s->query, text, s->data);
    g_free(s->query);
    g_free(s);
}
void city_ask(const char *query, CityAnswered done, gpointer data) {
    Search *s = g_new(Search, 1);
    *s = (Search){ g_strdup(query), done, data };
    char *url = place_url(query);
    if (!download(url, answered, s, NULL)) answered(NULL, s);
    g_free(url);
}
