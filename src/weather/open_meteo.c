#include "weather/open_meteo.h"
#include <json-glib/json-glib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct { char text[G_ASCII_DTOSTR_BUF_SIZE]; } Number; // always with a point, whatever the language
static Number number(double v) { Number n; g_ascii_dtostr(n.text, sizeof n.text, v); return n; }

static JsonObject *root(JsonParser *p, const char *json) { // NULL if it is no object
    if (!json || !json_parser_load_from_data(p, json, -1, NULL)) return NULL;
    JsonNode *n = json_parser_get_root(p);
    return n && JSON_NODE_HOLDS_OBJECT(n) ? json_node_get_object(n) : NULL;
}

// ---------- forecast ----------

char *forecast_url(double lat, double lon) {
    return g_strdup_printf("https://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s"
        "&hourly=temperature_2m,weather_code&daily=sunrise,sunset&timezone=auto&forecast_days=1",
        number(lat).text, number(lon).text);
}

char *forecast_tag(const char *json, double lat, double lon) {
    if (!json || json[0] != '{') return NULL;
    return g_strdup_printf("{\"pw_lat\":%s,\"pw_lon\":%s,%s", number(lat).text, number(lon).text, json + 1);
}

static double time_of_day(const char *iso) { // in hours
    int h = 0, m = 0;
    const char *t = iso ? strchr(iso, 'T') : NULL;
    if (t) sscanf(t, "T%d:%d", &h, &m);
    return h + m / 60.0;
}
static JsonArray *list(JsonObject *o, const char *name, guint least) { // NULL if it is shorter
    JsonArray *a = json_object_has_member(o, name) ? json_object_get_array_member(o, name) : NULL;
    return a && json_array_get_length(a) >= least ? a : NULL;
}
static gboolean is_for(JsonObject *o, double lat, double lon) {
    return fabs(json_object_get_double_member_with_default(o, "pw_lat", 999) - lat) <= .01
        && fabs(json_object_get_double_member_with_default(o, "pw_lon", 999) - lon) <= .01;
}

static gboolean read_day(Forecast *f, JsonObject *o) {
    if (!json_object_has_member(o, "hourly") || !json_object_has_member(o, "daily")) return FALSE;
    JsonObject *hourly = json_object_get_object_member(o, "hourly"), *daily = json_object_get_object_member(o, "daily");
    if (!hourly || !daily) return FALSE;
    JsonArray *temp = list(hourly, "temperature_2m", 24), *code = list(hourly, "weather_code", 24);
    JsonArray *rise = list(daily, "sunrise", 1), *set = list(daily, "sunset", 1), *when = list(daily, "time", 1);
    if (!temp || !code || !rise || !set || !when) return FALSE;

    Forecast day = { .utc_offset = json_object_get_int_member_with_default(o, "utc_offset_seconds", 0), .known = TRUE };
    time_t now = time(NULL) + day.utc_offset;
    char today[16];
    strftime(today, sizeof today, "%F", gmtime(&now));
    if (g_strcmp0(today, json_array_get_string_element(when, 0))) return FALSE; // yesterday's cache
    day.day = gmtime(&now)->tm_yday;
    for (int i = 0; i < 24; i++)
        day.hours[i] = (Hour){ json_array_get_double_element(temp, i), (int)json_array_get_int_element(code, i) };
    day.sunrise = time_of_day(json_array_get_string_element(rise, 0));
    day.sunset = time_of_day(json_array_get_string_element(set, 0));
    if (day.sunset <= day.sunrise) { day.sunrise = 6; day.sunset = 18; } // polar day and night
    *f = day;
    return TRUE;
}

gboolean forecast_read(Forecast *f, const char *tagged, double lat, double lon) {
    JsonParser *p = json_parser_new();
    JsonObject *o = root(p, tagged);
    gboolean ok = o && is_for(o, lat, lon) && read_day(f, o);
    g_object_unref(p);
    return ok;
}

// ---------- places ----------

char *place_url(const char *query) {
    char *q = g_uri_escape_string(query, NULL, FALSE);
    char *url = g_strdup_printf("https://geocoding-api.open-meteo.com/v1/search?count=1&name=%s", q);
    g_free(q);
    return url;
}

PlaceAnswer place_read(Place *place, char **country, const char *json) {
    JsonParser *p = json_parser_new();
    JsonObject *o = root(p, json);
    PlaceAnswer answer = o ? PLACE_UNKNOWN : PLACE_UNREACHABLE;
    JsonArray *results = o ? list(o, "results", 1) : NULL;
    if (results) {
        JsonObject *hit = json_array_get_object_element(results, 0);
        *place = (Place){
            .name = g_strdup(json_object_get_string_member(hit, "name")),
            .lat = json_object_get_double_member(hit, "latitude"),
            .lon = json_object_get_double_member(hit, "longitude"),
            .known = TRUE,
        };
        *country = g_strdup(json_object_get_string_member_with_default(hit, "country", "?"));
        answer = PLACE_FOUND;
    }
    g_object_unref(p);
    return answer;
}
