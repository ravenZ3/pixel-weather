#include "ui/widget.h"
#include "ui/x11.h"
#include <gtk4-layer-shell.h>
#include <math.h>
#include <string.h>

static double scale_of(GtkWidget *window) { return gdk_surface_get_scale(gtk_native_get_surface(GTK_NATIVE(window))); }
static GdkMonitor *first_monitor(void) { return g_list_model_get_item(gdk_display_get_monitors(gdk_display_get_default()), 0); }

// ---------- size ----------

double widget_zoom(const Widget *w) { return w->model->settings.size > 0 ? w->model->settings.size / 100.0 : 1; }

// An art pixel, half a unit, is always a whole number of screen pixels, so the art stays crisp at any scaling.
double widget_unit(const Widget *w) {
    double scale = 1;
    if (gtk_native_get_surface(GTK_NATIVE(w->win))) scale = scale_of(w->win);
    else { // not on screen yet
        GdkMonitor *m = first_monitor();
        if (m) { scale = gdk_monitor_get_scale(m); g_object_unref(m); }
    }
    int pixel = w->model->settings.pixel > 0 ? w->model->settings.pixel : MAX(1, (int)round(.8 * scale));
    return 2 * pixel / scale * widget_zoom(w);
}

// ---------- where ----------

static void desktop_size(const Widget *w, double *width, double *height) { // the part of the screen that panels leave free
    if (!w->layered) {
        double scale = scale_of(w->win);
        *width = w->x11_desk.width / scale; *height = w->x11_desk.height / scale;
        return;
    }
    *width = gtk_widget_get_width(w->desk_area); *height = gtk_widget_get_height(w->desk_area);
    if (*width > 1) return;
    GdkRectangle r = { 0, 0, 1920, 1080 }; // not on screen yet
    GdkMonitor *m = first_monitor();
    if (m) { gdk_monitor_get_geometry(m, &r); g_object_unref(m); }
    *width = r.width; *height = r.height;
}

static double along_edge(const Settings *s, const char *start, const char *end, double room, double size) {
    if (strstr(s->corner, start)) return s->margin;
    if (strstr(s->corner, end)) return room - size - s->margin;
    return (room - size) / 2;
}

// Where it was dragged to, or in its corner. The shadow may hang over the edge.
void place_spot(const Widget *w, double *x, double *y) {
    const Settings *s = &w->model->settings;
    double unit = widget_unit(w), width = (W + 2 * w->pad) * unit, height = (H + 2 * w->pad) * unit, over = w->pad * unit;
    double room_w, room_h;
    desktop_size(w, &room_w, &room_h);
    *x = s->placed ? s->x : along_edge(s, "left", "right", room_w, width);
    *y = s->placed ? s->y : along_edge(s, "top", "bottom", room_h, height);
    *x = MAX(MIN(*x, room_w - width + over), -over);
    *y = MAX(MIN(*y, room_h - height + over), -over);
}

void place_settle(Widget *w) {
    double scale = scale_of(w->desk);
    place_spot(w, &w->card.x, &w->card.y);
    w->card.x = round(w->card.x * scale) / scale; w->card.y = round(w->card.y * scale) / scale; // whole screen pixels stay sharp
}

void place_to_card(const Widget *w, GtkWidget *from, double *x, double *y) {
    double left = 0, top = 0;
    if (from == w->desk_area) place_spot(w, &left, &top);
    *x = (*x - left) / widget_unit(w) - w->pad;
    *y = (*y - top) / widget_unit(w) - w->pad;
}

// ---------- moving the window ----------

static void place_on_layer(Widget *w) {
    const Settings *s = &w->model->settings;
    GtkWindow *win = GTK_WINDOW(w->win);
    double x = s->margin, y = s->margin;
    if (s->placed) place_spot(w, &x, &y);
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_LEFT, s->placed || strstr(s->corner, "left"));
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_TOP, s->placed || strstr(s->corner, "top"));
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_RIGHT, !s->placed && strstr(s->corner, "right"));
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_BOTTOM, !s->placed && strstr(s->corner, "bottom"));
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_LEFT, round(x));
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_RIGHT, round(x));
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_TOP, round(y));
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_BOTTOM, round(y));
}
static void place_on_x11(Widget *w) {
    double x, y;
    if (!x11_usable_area(w->win, &w->x11_desk)) return;
    double scale = scale_of(w->win);
    place_spot(w, &x, &y);
    x11_put(w->win, w->x11_desk.x + round(x * scale), w->x11_desk.y + round(y * scale));
}
void place_window(Widget *w) { if (w->layered) place_on_layer(w); else place_on_x11(w); }

// ---------- between window and desk ----------

static gboolean lifted(gpointer widget) {
    Widget *w = widget;
    w->handover = 0;
    w->on_window = FALSE;
    gtk_widget_queue_draw(w->area);
    return G_SOURCE_REMOVE;
}
static gboolean landed(gpointer widget) {
    Widget *w = widget;
    w->handover = 0;
    w->on_desk = FALSE;
    gtk_widget_queue_draw(w->desk_area);
    return G_SOURCE_REMOVE;
}
void place_lift(Widget *w, gboolean up) { // the new place shows the card just before the old one lets go of it, so it never blinks
    if (!w->layered || w->aloft == up) return;
    if (w->handover) g_source_remove(w->handover);
    w->on_window = w->on_desk = TRUE;
    w->aloft = up;
    if (!up) place_window(w);
    widget_redraw(w);
    w->handover = up ? g_timeout_add(35, lifted, w) : g_timeout_add(120, landed, w);
}
