// The widget on the desktop. Its parts:
//   widget.c   makes the windows and moves the hours
//   place.c    where the card is, and on which layer
//   pointer.c  hovering, scrubbing through the hours, dragging the card
//   card.c     draws the card
//   x11.c      what only X11 needs
//
// With layer-shell the window is only as big as the card, which keeps it cheap. But a window that moves under a drag shifts the
// pointer's coordinates, and one that stays loses the pointer. So while the pointer is over the card it is drawn on the desk,
// a see-through layer over the whole desktop that costs nothing the rest of the time.
#pragma once
#include "app/model.h"
#include "render/sheet.h"
#include <gtk/gtk.h>

#define PAD (EDGE / 2) // the shadow, in layout units

typedef struct {
    gboolean on_chart;   // the pointer is over the hours
    enum { IDLE, SCRUBBING, PRESSED, CARRYING } drag; // hours; the card, not moved yet; the card
    GtkWidget *held;     // which of the two a drag began on, or NULL
    double grab_x, grab_y; // pointer minus card when it was picked up
    guint leaving;       // a timer: the pointer seems to have gone
    const char *cursor;
} Pointer;

typedef struct {
    Model *model;
    GtkWidget *win, *area;       // as big as the card
    GtkWidget *desk, *desk_area; // over the whole desktop; only with layer-shell
    gboolean layered;            // layer-shell is there
    int pad;                     // PAD, or 0 where nothing can be transparent

    gboolean aloft;              // the card belongs on the desk now
    gboolean on_window, on_desk; // where it is drawn; both for a moment when it changes hands
    guint handover;
    Point card;                  // its place inside the widget that is being painted
    GdkRectangle x11_desk;       // usable part of the first monitor, in screen pixels

    Pointer pointer;
    gboolean moving;             // the hours are
    gint64 last_frame;
} Widget;

// widget.c
void widget_open(Widget *w, GtkApplication *app, Model *m);
void widget_fit(Widget *w);                // after a change of size or place in the settings
void widget_redraw(Widget *w);
void widget_go(Widget *w, double hour);    // moves there
void widget_go_home(Widget *w);            // to the hour it is now
gboolean widget_in_use(const Widget *w);   // someone is looking at another hour

// place.c
double widget_zoom(const Widget *w);       // under 1 the picture is averaged down
double widget_unit(const Widget *w);       // size of a layout unit
void place_spot(const Widget *w, double *x, double *y); // top left of the widget on the desktop
void place_settle(Widget *w);              // works out w->card on the desk
void place_window(Widget *w);              // moves the window there
void place_lift(Widget *w, gboolean up);   // onto the desk, or back
void place_to_card(const Widget *w, GtkWidget *from, double *x, double *y); // from a widget's coordinates to layout units

// pointer.c
void pointer_follow(Widget *w, GtkWidget *on);

// card.c
GtkWidget *card_new(Widget *w);
