#include "app/settings.h"
#include <string.h>

static char *settings_path(void) { return g_build_filename(g_get_user_config_dir(), "pixel-weather.conf", NULL); }

// ---------- reading ----------

static int integer(GKeyFile *k, const char *key, int otherwise) {
    return g_key_file_has_key(k, "widget", key, NULL) ? g_key_file_get_integer(k, "widget", key, NULL) : otherwise;
}

static char *typed_city(GKeyFile *k) { // what the user wrote after city=, or NULL
    char *c = g_key_file_get_string(k, "place", "city", NULL);
    if (!c) return NULL;
    g_strstrip(c);
    int n = strlen(c);
    if (n > 1 && c[0] == '"' && c[n - 1] == '"') { c[n - 1] = 0; memmove(c, c + 1, n - 1); }
    if (!c[0]) g_clear_pointer(&c, g_free);
    return c;
}

static void read_place(Settings *s, GKeyFile *k) {
    g_free(s->place.name);
    g_clear_pointer(&s->wanted, g_free);
    s->place.name = g_key_file_get_string(k, "place", "name", NULL);
    s->place.lat = g_key_file_get_double(k, "place", "latitude", NULL);
    s->place.lon = g_key_file_get_double(k, "place", "longitude", NULL);
    s->place.known = s->place.name && g_key_file_has_key(k, "place", "latitude", NULL)
        && g_key_file_has_key(k, "place", "longitude", NULL);
    char *city = typed_city(k), *searched = g_key_file_get_string(k, "place", "searched", NULL);
    if (city && g_strcmp0(city, searched)) { // a new one
        s->wanted = g_steal_pointer(&city);
        s->place.known = FALSE;
    }
    g_free(city);
    g_free(searched);
}

static void read_widget(Settings *s, GKeyFile *k) {
    g_free(s->corner);
    s->corner = g_key_file_get_string(k, "widget", "corner", NULL);
    if (!s->corner) s->corner = g_strdup("bottom-right");
    s->margin = integer(k, "margin", 16);
    s->size = CLAMP(integer(k, "size", 65), 40, 100);
    s->pixel = CLAMP(integer(k, "pixel", 0), 0, 12);
    s->placed = g_key_file_has_key(k, "widget", "x", NULL) && g_key_file_has_key(k, "widget", "y", NULL);
    s->x = integer(k, "x", 0);
    s->y = integer(k, "y", 0);
    char *scene = g_key_file_get_string(k, "widget", "scene", NULL);
    char *units = g_key_file_get_string(k, "widget", "units", NULL), *clock = g_key_file_get_string(k, "widget", "clock", NULL);
    s->scene = scene_named(scene);
    s->fahrenheit = units && g_ascii_toupper(units[0]) == 'F';
    s->clock24 = !g_strcmp0(clock, "24");
    g_free(scene); g_free(units); g_free(clock);
}

void settings_load(Settings *s) {
    GKeyFile *k = g_key_file_new();
    char *path = settings_path();
    g_key_file_load_from_file(k, path, 0, NULL);
    read_place(s, k);
    read_widget(s, k);
    g_free(path);
    g_key_file_free(k);
}

// ---------- writing: only our keys, the rest and the comments stay ----------

static GKeyFile *open_to_change(const char *path) {
    GKeyFile *k = g_key_file_new();
    g_key_file_load_from_file(k, path, G_KEY_FILE_KEEP_COMMENTS, NULL);
    return k;
}

void settings_save_position(int x, int y) {
    char *path = settings_path();
    GKeyFile *k = open_to_change(path);
    g_key_file_set_integer(k, "widget", "x", x);
    g_key_file_set_integer(k, "widget", "y", y);
    if (!g_key_file_save_to_file(k, path, NULL)) g_printerr("cannot write %s\n", path);
    g_key_file_free(k);
    g_free(path);
}

static void set_degrees(GKeyFile *k, const char *key, double v) {
    char s[G_ASCII_DTOSTR_BUF_SIZE];
    g_key_file_set_string(k, "place", key, g_ascii_formatd(s, sizeof s, "%.2f", v)); // about 1 km is plenty
}

char *settings_save_place(const char *query, const Place *p, GError **error) {
    char *path = settings_path();
    GKeyFile *k = open_to_change(path);
    g_key_file_set_string(k, "place", "city", query);
    g_key_file_set_string(k, "place", "searched", query);
    g_key_file_set_string(k, "place", "name", p->name);
    set_degrees(k, "latitude", p->lat);
    set_degrees(k, "longitude", p->lon);
    g_mkdir_with_parents(g_get_user_config_dir(), 0700);
    if (!g_key_file_save_to_file(k, path, error)) g_clear_pointer(&path, g_free);
    g_key_file_free(k);
    return path;
}
