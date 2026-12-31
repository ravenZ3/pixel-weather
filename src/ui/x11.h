// Places a window with the calls that only X11 has. Every one does nothing on another display.
#pragma once
#include <gtk/gtk.h>

gboolean x11_usable_area(GtkWidget *win, GdkRectangle *area); // of the first monitor, without panels, in screen pixels
void x11_put(GtkWidget *win, int x, int y);                   // below other windows, on every desktop
void x11_make_utility(GtkWidget *win);                        // before it appears: floats, even in tiling window managers
void x11_pointer(GtkWidget *win, int *x, int *y);             // on the screen
