#include "weather/fetcher.h"
#include "weather/download.h"
#include "weather/open_meteo.h"
#include <glib/gstdio.h>
#include <time.h>

#define REFRESH (30 * 60) // seconds between forecasts
#define RETRY 60          // and between tries when offline

static char *cache_path(void) { return g_build_filename(g_get_user_cache_dir(), "pixel-weather.json", NULL); }

static void remember(const char *tagged) {
    char *path = cache_path();
    g_mkdir_with_parents(g_get_user_cache_dir(), 0700);
    g_file_set_contents(path, tagged, -1, NULL);
    g_free(path);
}

void fetcher_restart(Fetcher *f) {
    char *path = cache_path(), *json = NULL;
    f->forecast->known = FALSE;
    f->fetched = 0;
    if (f->place->known && g_file_get_contents(path, &json, NULL, NULL))
        forecast_read(f->forecast, json, f->place->lat, f->place->lon);
    g_free(path);
    g_free(json);
}

static void answered(const char *json, gpointer fetcher) {
    Fetcher *f = fetcher;
    f->busy = FALSE;
    if (f->lat != f->place->lat || f->lon != f->place->lon) return; // the place changed meanwhile
    char *tagged = forecast_tag(json, f->lat, f->lon);
    if (tagged && forecast_read(f->forecast, tagged, f->lat, f->lon)) {
        f->fetched = time(NULL);
        remember(tagged);
        f->arrived(f->data);
    }
    g_free(tagged);
}

void fetcher_ask(Fetcher *f) {
    if (!f->place->known || f->busy) return;
    GError *error = NULL;
    f->lat = f->place->lat; f->lon = f->place->lon;
    char *url = forecast_url(f->lat, f->lon);
    f->tried = time(NULL);
    f->busy = download(url, answered, f, &error);
    if (error) { g_printerr("cannot run curl: %s\n", error->message); g_error_free(error); }
    g_free(url);
}

void fetcher_check(Fetcher *f) {
    gint64 now = time(NULL);
    gboolean stale = now - f->fetched > REFRESH || (f->forecast->known && day_now(f->forecast) != f->forecast->day);
    if (stale && now - f->tried >= RETRY) fetcher_ask(f);
}
