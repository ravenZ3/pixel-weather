// make check: the parts that can be tested without a desktop or a network.
#include "app/settings.h"
#include "render/sheet.h"
#include "weather/open_meteo.h"
#include <glib/gstdio.h>
#include <string.h>
#include <time.h>

// ---------- weather ----------

static Forecast day_of(int code) {
    Forecast f = NO_FORECAST;
    f.known = TRUE;
    for (int i = 0; i < 24; i++) f.hours[i] = (Hour){ i, code };
    return f;
}
static void test_light(void) {
    Forecast clear = day_of(0), rain = day_of(61), storm = day_of(95); // sunrise 6:30, sunset 18:00
    g_assert_cmpint(light_at(&clear, 7), ==, DAWN);
    g_assert_cmpint(light_at(&clear, 12), ==, NOON);
    g_assert_cmpint(light_at(&clear, 18), ==, DUSK);
    g_assert_cmpint(light_at(&clear, 23), ==, NIGHT);
    g_assert_cmpint(light_at(&storm, 12), ==, STORM);
    g_assert_false(dimmed_at(&clear, 23));
    g_assert_false(dimmed_at(&rain, 12));
    g_assert_true(dimmed_at(&rain, 23));
}
static void test_words(void) {
    Forecast clear = day_of(0);
    char s[16];
    g_assert_cmpstr(describe(&clear, 12), ==, "Sunny");
    g_assert_cmpstr(describe(&clear, 23), ==, "Clear night");
    clock_text(s, sizeof s, 12, FALSE, FALSE); g_assert_cmpstr(s, ==, "Noon");
    clock_text(s, sizeof s, 0, FALSE, FALSE); g_assert_cmpstr(s, ==, "12 am");
    clock_text(s, sizeof s, 18.25, TRUE, FALSE); g_assert_cmpstr(s, ==, "6:15 pm");
    clock_text(s, sizeof s, 18.25, TRUE, TRUE); g_assert_cmpstr(s, ==, "18:15");
}

// ---------- answers from the network ----------

static char *answer(const char *date, int hours) {
    GString *temp = g_string_new("1.5"), *code = g_string_new("3");
    for (int i = 1; i < hours; i++) { g_string_append(temp, ",1.5"); g_string_append(code, ",3"); }
    char *json = g_strdup_printf("{\"utc_offset_seconds\":0,\"hourly\":{\"temperature_2m\":[%s],\"weather_code\":[%s]},"
        "\"daily\":{\"time\":[\"%s\"],\"sunrise\":[\"%sT05:30\"],\"sunset\":[\"%sT20:15\"]}}", temp->str, code->str, date, date, date);
    g_string_free(temp, TRUE); g_string_free(code, TRUE);
    return json;
}
static gboolean reads(Forecast *f, const char *date, int hours, double lat) { // asked for 10, 20
    char *json = answer(date, hours), *tagged = forecast_tag(json, 10, 20);
    gboolean ok = forecast_read(f, tagged, lat, 20);
    g_free(json); g_free(tagged);
    return ok;
}
static void test_forecast(void) {
    char today[16];
    time_t now = time(NULL);
    strftime(today, sizeof today, "%F", gmtime(&now));
    Forecast f = NO_FORECAST;
    g_assert_false(reads(&f, "2020-01-01", 24, 10)); // yesterday's
    g_assert_false(reads(&f, today, 5, 10));         // cut short
    g_assert_false(reads(&f, today, 24, 11));        // another place
    g_assert_false(forecast_read(&f, "{broken", 10, 20));
    g_assert_null(forecast_tag("oops", 10, 20));
    g_assert_false(f.known);
    g_assert_true(reads(&f, today, 24, 10));
    g_assert_true(f.known);
    g_assert_cmpfloat(f.hours[23].temp, ==, 1.5);
    g_assert_cmpfloat(f.sunset, ==, 20.25);
}
static void test_place(void) {
    Place p = { 0 };
    char *country = NULL;
    g_assert_cmpint(place_read(&p, &country, NULL), ==, PLACE_UNREACHABLE);
    g_assert_cmpint(place_read(&p, &country, "{\"took\":1}"), ==, PLACE_UNKNOWN);
    g_assert_cmpint(place_read(&p, &country, "{\"results\":[{\"name\":\"Oslo\",\"latitude\":59.9,\"longitude\":10.7}]}"), ==, PLACE_FOUND);
    g_assert_cmpstr(p.name, ==, "Oslo");
    g_assert_cmpstr(country, ==, "?");
    char *url = place_url("São & co");
    g_assert_nonnull(strstr(url, "S%C3%A3o%20%26%20co"));
    g_free(url); g_free(p.name); g_free(country);
}

// ---------- settings ----------

static void test_settings(void) {
    char *path = g_build_filename(g_get_user_config_dir(), "pixel-weather.conf", NULL), *text;
    Settings s = { 0 };
    g_mkdir_with_parents(g_get_user_config_dir(), 0700);
    settings_load(&s); // no file yet
    g_assert_false(s.place.known);
    g_assert_cmpstr(s.corner, ==, "bottom-right");
    g_assert_cmpint(s.size, ==, 65);

    g_assert_true(g_file_set_contents(path, "# mine\n[place]\ncity=\"Oslo\"\n[widget]\nscene=valley\nsize=999\nunits=f\n", -1, NULL));
    settings_load(&s);
    g_assert_cmpstr(s.wanted, ==, "Oslo");
    g_assert_cmpstr(s.scene->name, ==, "rivendale");
    g_assert_cmpint(s.size, ==, 100);
    g_assert_true(s.fahrenheit);

    g_free(settings_save_place("Oslo", &(Place){ .name = "Oslo", .lat = 59.913, .lon = 10.739 }, NULL));
    settings_save_position(12, -3);
    settings_load(&s);
    g_assert_true(s.place.known && s.placed);
    g_assert_null(s.wanted);
    g_assert_cmpfloat(s.place.lat, ==, 59.91);
    g_assert_cmpint(s.y, ==, -3);
    g_assert_true(g_file_get_contents(path, &text, NULL, NULL));
    g_assert_nonnull(strstr(text, "# mine"));
    g_free(text);
    g_remove(path);
    g_free(path);
}

// ---------- scenes ----------

static void test_scene(gconstpointer data) { // fills in the form, and draws in every light without leaving the sheet
    const Scene *scene = data;
    g_assert_true(scene_named(scene->name) == scene);
    g_assert_true(scene->build && scene->sun && scene->moon);
    g_assert_cmpfloat(scene->horizon, <=, scene->shore);
    static const int codes[] = { 0, 2, 45, 65, 75, 95 };
    static Sheet sheet;
    Renderer *r = renderer_new();
    Digits digits = { .text = "-10", .roll = 1 };
    renderer_set_scene(r, scene);
    for (guint c = 0; c < G_N_ELEMENTS(codes); c++) for (int hour = 0; hour < 24; hour++) {
        Forecast f = day_of(codes[c]);
        sheet_draw(&sheet, r, &(View){ &f, &digits, hour + .3, hour * 3.7, c }, TRUE);
        g_assert_cmphex(sheet.pixels[0], ==, 0); // the corner of the shadow
        g_assert_cmphex(sheet.pixels[sheet.height / 2 * sheet.width + sheet.width / 2] >> 24, ==, 0xff);
    }
    g_free(r);
}

int main(int argc, char **argv) {
    g_test_init(&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL); // away from the real settings
    g_test_add_func("/weather/light", test_light);
    g_test_add_func("/weather/words", test_words);
    g_test_add_func("/network/forecast", test_forecast);
    g_test_add_func("/network/place", test_place);
    g_test_add_func("/settings", test_settings);
    for (int i = 0; scene_at(i); i++) {
        char *name = g_strconcat("/scene/", scene_at(i)->name, NULL);
        g_test_add_data_func(name, scene_at(i), test_scene);
        g_free(name);
    }
    return g_test_run();
}
