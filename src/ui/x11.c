#include "ui/x11.h"
#include <X11/Xatom.h>
#include <gdk/x11/gdkx.h>
#include <math.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS // GTK's X11 calls still work, but are marked as old

typedef struct { Display *display; Window root, window; GdkSurface *surface; } Shown;

static gboolean find(GtkWidget *win, Shown *s) {
    GdkDisplay *d = gtk_widget_get_display(win);
    s->surface = gtk_native_get_surface(GTK_NATIVE(win));
    if (!GDK_IS_X11_DISPLAY(d) || !s->surface) return FALSE;
    s->display = gdk_x11_display_get_xdisplay(d);
    s->root = DefaultRootWindow(s->display);
    s->window = gdk_x11_surface_get_xid(s->surface);
    return TRUE;
}

static void keep_clear_of_panels(const Shown *s, GdkRectangle *area) {
    Atom type;
    int format;
    unsigned long n, rest;
    unsigned char *data = NULL;
    if (XGetWindowProperty(s->display, s->root, XInternAtom(s->display, "_NET_WORKAREA", False), 0, 4, False, XA_CARDINAL,
            &type, &format, &n, &rest, &data) != Success || !data) return;
    long *v = (long *)data;
    GdkRectangle both;
    if (n == 4 && format == 32 && gdk_rectangle_intersect(area, &(GdkRectangle){ v[0], v[1], v[2], v[3] }, &both)) *area = both;
    XFree(data);
}

gboolean x11_usable_area(GtkWidget *win, GdkRectangle *area) {
    Shown s;
    if (!find(win, &s)) return FALSE;
    GdkMonitor *monitor = g_list_model_get_item(gdk_display_get_monitors(gtk_widget_get_display(win)), 0);
    if (!monitor) return FALSE;
    double scale = gdk_surface_get_scale(s.surface);
    int screen = DefaultScreen(s.display);
    GdkRectangle r, whole = { 0, 0, DisplayWidth(s.display, screen) / scale, DisplayHeight(s.display, screen) / scale };
    gdk_monitor_get_geometry(monitor, &r);
    g_object_unref(monitor);
    gdk_rectangle_intersect(&r, &whole, &r); // some servers report a monitor bigger than the screen
    *area = (GdkRectangle){ r.x * scale, r.y * scale, r.width * scale, r.height * scale };
    keep_clear_of_panels(&s, area);
    return TRUE;
}

void x11_put(GtkWidget *win, int x, int y) {
    static const char *const states[] = {
        "_NET_WM_STATE_BELOW", "_NET_WM_STATE_STICKY", "_NET_WM_STATE_SKIP_TASKBAR", "_NET_WM_STATE_SKIP_PAGER"
    };
    Shown s;
    if (!find(win, &s)) return;
    for (guint i = 0; i < G_N_ELEMENTS(states); i++) {
        XEvent e = { .xclient = { .type = ClientMessage, .window = s.window, .format = 32 } };
        e.xclient.message_type = XInternAtom(s.display, "_NET_WM_STATE", False);
        e.xclient.data.l[0] = 1; // add it
        e.xclient.data.l[1] = XInternAtom(s.display, states[i], False);
        e.xclient.data.l[3] = 1; // from an application
        XSendEvent(s.display, s.root, False, SubstructureNotifyMask | SubstructureRedirectMask, &e);
    }
    XMoveWindow(s.display, s.window, x, y);
    XFlush(s.display);
}

void x11_make_utility(GtkWidget *win) {
    Shown s;
    if (!find(win, &s)) return;
    Atom kind = XInternAtom(s.display, "_NET_WM_WINDOW_TYPE", False);
    Atom utility = XInternAtom(s.display, "_NET_WM_WINDOW_TYPE_UTILITY", False);
    XChangeProperty(s.display, s.window, kind, XA_ATOM, 32, PropModeReplace, (guchar *)&utility, 1);
}

void x11_pointer(GtkWidget *win, int *x, int *y) {
    Shown s;
    Window root, child;
    int in_x, in_y;
    unsigned mask;
    *x = *y = 0;
    if (find(win, &s)) XQueryPointer(s.display, s.root, &root, &child, x, y, &in_x, &in_y, &mask);
}

G_GNUC_END_IGNORE_DEPRECATIONS
