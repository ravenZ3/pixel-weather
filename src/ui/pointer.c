#include "ui/widget.h"
#include "ui/x11.h"
#include <math.h>

#define CHART_TOP (PIC_H - 6) // below this the pointer picks hours, above it the card
#define LINGER_MS 250

static GtkWidget *widget_of(gpointer controller) { return gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(controller)); }
static gboolean on_card(double x, double y) { return y > 0 && y < H && x > 0 && x < W; }

static void show_cursor(Widget *w, const char *name) {
    if (!g_strcmp0(w->pointer.cursor, name)) return;
    w->pointer.cursor = name;
    gtk_widget_set_cursor_from_name(w->area, name);
    if (w->desk_area) gtk_widget_set_cursor_from_name(w->desk_area, name);
}
static void go_to(Widget *w, double x) { widget_go(w, CLAMP(round((x - CHART_X - 2) / CHART_STEP), 0, 23)); } // x in layout units

// ---------- hovering ----------

static void stay(Widget *w) {
    if (w->pointer.leaving) g_source_remove(w->pointer.leaving);
    w->pointer.leaving = 0;
}
static gboolean gone(gpointer widget) {
    Widget *w = widget;
    w->pointer.leaving = 0;
    if (w->pointer.held) return G_SOURCE_REMOVE;
    w->pointer.on_chart = FALSE;
    widget_go_home(w);
    place_lift(w, FALSE);
    return G_SOURCE_REMOVE;
}
static void leave_soon(Widget *w) { // it may only be changing layers
    stay(w);
    w->pointer.leaving = g_timeout_add(LINGER_MS, gone, w);
}

static void moved(GtkEventControllerMotion *c, double x, double y, gpointer widget) {
    Widget *w = widget;
    Pointer *p = &w->pointer;
    stay(w);
    if (p->drag != IDLE) return;
    if (widget_of(c) == w->area) place_lift(w, TRUE);
    place_to_card(w, widget_of(c), &x, &y);
    p->on_chart = on_card(x, y) && y > CHART_TOP;
    show_cursor(w, p->on_chart ? "ew-resize" : "grab");
    if (p->on_chart) go_to(w, x); else widget_go_home(w);
}
static void left(GtkEventControllerMotion *c, gpointer widget) {
    (void)c;
    Widget *w = widget;
    if (w->layered) { leave_soon(w); return; }
    w->pointer.on_chart = FALSE;
    if (w->pointer.drag != SCRUBBING) widget_go_home(w);
}

// ---------- dragging: the hours, wherever the pointer or finger goes, or the whole card ----------

// the pointer; on X11 the window moves with it, so ask for it on the screen
static void to_desktop(const Widget *w, double *x, double *y) {
    if (w->layered) return;
    int on_x, on_y;
    double scale = gdk_surface_get_scale(gtk_native_get_surface(GTK_NATIVE(w->win)));
    x11_pointer(w->win, &on_x, &on_y);
    *x = (on_x - w->x11_desk.x) / scale; *y = (on_y - w->x11_desk.y) / scale;
}

static void drag_begin(GtkGestureDrag *g, double x, double y, gpointer widget) {
    Widget *w = widget;
    Pointer *p = &w->pointer;
    double card_x = x, card_y = y;
    p->held = widget_of(g);
    stay(w);
    if (w->layered) widget_redraw(w); // the desk takes the pointer everywhere until it is let go
    place_to_card(w, p->held, &card_x, &card_y);
    if (card_y >= CHART_TOP) {
        p->drag = SCRUBBING;
        go_to(w, card_x);
        return;
    }
    double left_x, top_y;
    place_spot(w, &left_x, &top_y);
    to_desktop(w, &x, &y);
    p->grab_x = x - left_x; p->grab_y = y - top_y;
    p->drag = PRESSED;
}

static void carry(Widget *w, double x, double y) {
    Settings *s = &w->model->settings;
    w->pointer.drag = CARRYING;
    show_cursor(w, "grabbing");
    to_desktop(w, &x, &y);
    s->placed = TRUE;
    s->x = round(x - w->pointer.grab_x); s->y = round(y - w->pointer.grab_y);
    if (w->layered) widget_redraw(w); else place_window(w);
    place_lift(w, TRUE);
}
static void drag_update(GtkGestureDrag *g, double dx, double dy, gpointer widget) {
    Widget *w = widget;
    Pointer *p = &w->pointer;
    double x, y;
    if (!gtk_gesture_drag_get_start_point(g, &x, &y)) return;
    x += dx; y += dy;
    if (p->drag == CARRYING || (p->drag == PRESSED && hypot(dx, dy) > 4)) carry(w, x, y); // a click is not a move
    else if (p->drag == SCRUBBING) { place_to_card(w, p->held, &x, &y); go_to(w, x); }
}

static void remember_place(Widget *w) {
    double x, y;
    place_spot(w, &x, &y);
    w->model->settings.x = round(x); w->model->settings.y = round(y);
    settings_save_position(w->model->settings.x, w->model->settings.y);
}
static void drag_end(GtkGestureDrag *g, double dx, double dy, gpointer widget) {
    Widget *w = widget;
    Pointer *p = &w->pointer;
    GtkWidget *from = p->held;
    gboolean touch = gdk_device_get_source(gtk_gesture_get_device(GTK_GESTURE(g))) == GDK_SOURCE_TOUCHSCREEN;
    double x = 0, y = 0;
    p->held = NULL;
    gtk_gesture_drag_get_start_point(g, &x, &y);
    x += dx; y += dy;
    place_to_card(w, from, &x, &y);
    gboolean over = !touch && on_card(x, y);
    if (p->drag == CARRYING) remember_place(w);
    if (p->drag == SCRUBBING) {
        p->on_chart = over && y > CHART_TOP;
        if (!p->on_chart) widget_go_home(w);
    } else if (p->drag != IDLE) show_cursor(w, "grab");
    p->drag = IDLE;
    if (!w->layered) return;
    if (from == w->area) place_lift(w, FALSE); // a finger, or a press before the card had changed layers
    else if (!over) leave_soon(w);             // let go outside the card: nobody will report the pointer leaving
    widget_redraw(w);
}

void pointer_follow(Widget *w, GtkWidget *on) {
    GtkEventController *motion = gtk_event_controller_motion_new();
    g_signal_connect(motion, "enter", G_CALLBACK(moved), w);
    g_signal_connect(motion, "motion", G_CALLBACK(moved), w);
    g_signal_connect(motion, "leave", G_CALLBACK(left), w);
    gtk_widget_add_controller(on, motion);
    GtkGesture *drag = gtk_gesture_drag_new();
    g_signal_connect(drag, "drag-begin", G_CALLBACK(drag_begin), w);
    g_signal_connect(drag, "drag-update", G_CALLBACK(drag_update), w);
    g_signal_connect(drag, "drag-end", G_CALLBACK(drag_end), w);
    gtk_widget_add_controller(on, GTK_EVENT_CONTROLLER(drag));
}
