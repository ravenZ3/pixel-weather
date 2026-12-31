// Pixel-art weather widget for the Linux desktop.
// There are no image files. A scene is drawn as materials with a brightness (scenes/), then painted once for each kind of
// light (render/artwork.c). Every frame adds what moves: sky, sun, clouds, water, rain, digits, chart (render/renderer.c).
// Wayland with layer-shell: sits on the desktop layer. X11, or Wayland without layer-shell: a window kept below others.
#include "app/app.h"
#include "app/city.h"
#include "app/preview.h"
#include "scenes/scene.h"
#include <gdk/wayland/gdkwayland.h>
#include <gtk/gtk.h>
#include <gtk4-layer-shell.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int usage(void) {
    g_printerr("usage: pixel-weather [--place CITY] [--preview FILE HOUR WMO_CODE [");
    for (int i = 0; scene_at(i); i++) g_printerr("%s%s", i ? "|" : "", scene_at(i)->name);
    g_printerr("]]\n");
    return 2;
}

// Wayland without layer-shell (GNOME) cannot pin windows to the desktop, but XWayland can.
static gboolean needs_xwayland(void) {
    if (!g_getenv("WAYLAND_DISPLAY") || !g_getenv("DISPLAY") || g_getenv("GDK_BACKEND")) return FALSE;
    if (!gtk_init_check()) exit(1);
    return !GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default()) || !gtk_layer_is_supported();
}

int main(int argc, char **argv) {
    if ((argc == 5 || argc == 6) && !strcmp(argv[1], "--preview"))
        return !preview_write(argv[2], g_ascii_strtod(argv[3], NULL), atoi(argv[4]), argc == 6 ? argv[5] : NULL);
    if (argc == 3 && !strcmp(argv[1], "--place")) { if (city_find(argv[2]) != CITY_SAVED) return 1; }
    else if (argc > 1) return usage();
    g_setenv("GSK_RENDERER", "cairo", FALSE); // a small 2D picture: no need to keep a GPU context around
    if (needs_xwayland()) {
        g_setenv("GDK_BACKEND", "x11", TRUE);
        execv("/proc/self/exe", (char *[]){ argv[0], NULL });
    }
    return app_run(argv[0]);
}
