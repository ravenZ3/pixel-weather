#include "ui/widget.h"
#include "ui/x11.h"
#include <gdk/wayland/gdkwayland.h>
#include <gtk4-layer-shell.h>
#include <math.h>

#define CALM_MS 125 // time between frames: water, clouds and stars
#define WET_MS 80   // rain and snow need smoother motion
#define SETTLE_MS 100 // until an X11 window manager has taken note of the window

void widget_redraw(Widget *w) {
    if (w->on_window) gtk_widget_queue_draw(w->area);
    if (w->on_desk) gtk_widget_queue_draw(w->desk_area);
}

// ---------- motion ----------

static gboolean step(GtkWidget *area, GdkFrameClock *clock, gpointer widget) {
    (void)area;
    Widget *w = widget;
    gint64 now = gdk_frame_clock_get_frame_time(clock);
    gboolean there = model_step(w->model, MIN((now - w->last_frame) / 1e6, .05));
    w->last_frame = now;
    widget_redraw(w);
    if (there) w->moving = FALSE;
    return there ? G_SOURCE_REMOVE : G_SOURCE_CONTINUE;
}
void widget_go(Widget *w, double hour) {
    w->model->target = hour;
    if (w->moving || model_at_rest(w->model)) return;
    w->moving = TRUE;
    w->last_frame = g_get_monotonic_time();
    gtk_widget_add_tick_callback(w->area, step, w, NULL);
}
void widget_go_home(Widget *w) { widget_go(w, hour_now(&w->model->forecast)); }
gboolean widget_in_use(const Widget *w) { return w->pointer.on_chart || w->pointer.drag == SCRUBBING; }

static gboolean idle_frame(gpointer widget) {
    Widget *w = widget;
    Mood m = mood_at(&w->model->forecast, model_hour(w->model));
    if (!w->moving) widget_redraw(w);
    g_timeout_add(m.rain || m.snow ? WET_MS : CALM_MS, idle_frame, w);
    return G_SOURCE_REMOVE;
}

// ---------- size ----------

static gboolean place_later(gpointer widget) { place_window(widget); return G_SOURCE_REMOVE; }

static int whole_pixels(double size, double scale) { // of the screen, or it would be blurred
    int n = ceil(size - .001);
    for (int i = 0; i < 8 && fabs(n * scale - round(n * scale)) > .01; i++) n++;
    return n;
}
void widget_fit(Widget *w) {
    GdkSurface *s = gtk_native_get_surface(GTK_NATIVE(w->win));
    double unit = widget_unit(w), scale = s ? gdk_surface_get_scale(s) : 1;
    int width = whole_pixels((W + 2 * w->pad) * unit, scale), height = whole_pixels((H + 2 * w->pad) * unit, scale);
    gtk_widget_set_size_request(w->area, width, height);
    gtk_window_set_default_size(GTK_WINDOW(w->win), width, height);
    if (w->layered) { place_window(w); widget_redraw(w); }
    else if (gtk_widget_get_mapped(w->win)) g_timeout_add(SETTLE_MS, place_later, w);
}

// ---------- opening ----------

static void rescaled(GObject *surface, GParamSpec *p, gpointer widget) { (void)surface; (void)p; widget_fit(widget); }
static void realized(GtkWidget *win, gpointer widget) {
    Widget *w = widget;
    g_signal_connect(gtk_native_get_surface(GTK_NATIVE(win)), "notify::scale", G_CALLBACK(rescaled), w);
    if (!w->layered) x11_make_utility(win);
    widget_fit(w);
}
static void mapped(GtkWidget *win, gpointer widget) {
    (void)win;
    Widget *w = widget;
    if (!w->layered) g_timeout_add(SETTLE_MS, place_later, w);
}

static GtkWidget *new_window(GtkApplication *app, GtkWidget *child) {
    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Pixel weather");
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_child(GTK_WINDOW(win), child);
    return win;
}
static void put_on_layer(GtkWidget *win, const char *name) {
    gtk_layer_init_for_window(GTK_WINDOW(win));
    gtk_layer_set_namespace(GTK_WINDOW(win), name);
    gtk_layer_set_layer(GTK_WINDOW(win), GTK_LAYER_SHELL_LAYER_BOTTOM);
}

void widget_open(Widget *w, GtkApplication *app, Model *m) {
    GdkDisplay *display = gdk_display_get_default();
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css, "window { background: transparent; box-shadow: none; }");
    gtk_style_context_add_provider_for_display(display, GTK_STYLE_PROVIDER(css), 900);
    g_object_unref(css);

    *w = (Widget){ .model = m, .on_window = TRUE };
    w->layered = GDK_IS_WAYLAND_DISPLAY(display) && gtk_layer_is_supported();
    w->pad = gdk_display_is_composited(display) ? PAD : 0; // no transparency: a plain square card
    w->area = card_new(w);
    w->win = new_window(app, w->area);
    if (w->layered) {
        put_on_layer(w->win, "pixel-weather");
        w->desk_area = card_new(w);
        w->desk = new_window(app, w->desk_area);
        put_on_layer(w->desk, "pixel-weather-desk");
        for (int e = 0; e < GTK_LAYER_SHELL_EDGE_ENTRY_NUMBER; e++) gtk_layer_set_anchor(GTK_WINDOW(w->desk), e, TRUE);
        pointer_follow(w, w->desk_area);
    } else gtk_window_set_resizable(GTK_WINDOW(w->win), FALSE);
    pointer_follow(w, w->area);
    g_signal_connect(w->win, "realize", G_CALLBACK(realized), w);
    g_signal_connect(w->win, "map", G_CALLBACK(mapped), w);
    widget_fit(w);
    g_timeout_add(CALM_MS, idle_frame, w);
    if (w->desk) gtk_window_present(GTK_WINDOW(w->desk));
    gtk_window_present(GTK_WINDOW(w->win));
}
