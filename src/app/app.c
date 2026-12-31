#include "app/app.h"
#include "app/city.h"
#include "ui/widget.h"
#include "weather/fetcher.h"
#include <time.h>

#define ID "io.github.pixel_weather"
#define CHECK_S 10
#define RETRY 60 // seconds between searches for a city when offline

typedef struct {
    Model model;
    Widget widget;
    Fetcher fetcher;
    gboolean searching;
    gint64 searched;
} App;

// ---------- forecast ----------

static void refresh(App *a) { // new weather or settings
    model_changed(&a->model);
    if (!widget_in_use(&a->widget)) widget_go_home(&a->widget);
    model_show_temperature(&a->model);
    widget_go(&a->widget, a->model.target); // rolls the digits, if they changed
    widget_redraw(&a->widget);
}
static void forecast_arrived(gpointer app) { refresh(app); }

// ---------- city= in the settings ----------

static void city_answered(const char *query, const char *answer, gpointer app) {
    App *a = app;
    Settings *s = &a->model.settings;
    a->searching = FALSE;
    if (g_strcmp0(query, s->wanted)) return; // the settings changed meanwhile
    switch (city_save(query, answer)) {
    case CITY_SAVED:
        model_load_settings(&a->model);
        widget_fit(&a->widget);
        fetcher_ask(&a->fetcher);
        break;
    case CITY_UNKNOWN:
        a->model.city_unknown = TRUE;
        g_clear_pointer(&s->wanted, g_free);
        model_changed(&a->model);
        break;
    case CITY_FAILED: // again in a minute
        break;
    }
    widget_redraw(&a->widget);
}
static void find_city(App *a) {
    if (!a->model.settings.wanted || a->searching) return;
    a->searched = time(NULL);
    a->searching = TRUE;
    city_ask(a->model.settings.wanted, city_answered, a);
}

// ---------- running ----------

static gboolean check(gpointer app) { // by wall clock, so it also catches up after suspend
    App *a = app;
    fetcher_check(&a->fetcher);
    if (a->model.settings.wanted && time(NULL) - a->searched >= RETRY) find_city(a);
    if (!widget_in_use(&a->widget)) widget_go_home(&a->widget);
    return G_SOURCE_CONTINUE;
}

static void activate(GtkApplication *gtk, gpointer app) { // at the start, and whenever it is started again: settings changed
    App *a = app;
    model_load_settings(&a->model);
    fetcher_restart(&a->fetcher);
    if (a->widget.win) {
        widget_fit(&a->widget);
        refresh(a);
    } else {
        model_jump(&a->model, hour_now(&a->model.forecast));
        widget_open(&a->widget, gtk, &a->model);
        g_timeout_add_seconds(CHECK_S, check, a);
    }
    fetcher_ask(&a->fetcher);
    find_city(a);
}

int app_run(char *program) {
    static App app;
    model_init(&app.model);
    app.fetcher = (Fetcher){
        .place = &app.model.settings.place, .forecast = &app.model.forecast, .arrived = forecast_arrived, .data = &app
    };
    GtkApplication *gtk = gtk_application_new(ID, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk, "activate", G_CALLBACK(activate), &app);
    int status = g_application_run(G_APPLICATION(gtk), 1, &program);
    g_object_unref(gtk);
    return status;
}
