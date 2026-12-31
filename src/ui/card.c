#include "ui/text.h"
#include "ui/widget.h"
#include <math.h>
#include <string.h>

// GTK repaints only where render nodes changed, so strips of the picture that look the same keep their node.
// Repainted areas must end on whole pixels of both the screen and GTK, or fractional scaling leaves faint lines there.
#define STRIPS 128
#define STRIP_ROWS 6 // at least

typedef struct { // for what the nodes were made
    double unit, x, y;
    int width;
} Fit;

// What was drawn last. Shared by the window and the desk, as only one of them shows the card.
typedef struct {
    Sheet sheet;
    Shrunk shrunk;
    guint32 before[SHEET_ROWS * SHEET_COLS]; // the sheet as the strips show it
    int count, first_row[STRIPS + 1];
    GskRenderNode *strips[STRIPS];
    GskRenderNode *words[2]; // place and weather; hours. Apart, so that the water between them never repaints text
    Fit fit;
    double words_hour;
    int words_revision;
} Drawn;

typedef struct { GtkWidget parent; Widget *widget; Drawn *drawn; } Card;
typedef struct { GtkWidgetClass parent; } CardClass;
G_DEFINE_TYPE(Card, card, GTK_TYPE_WIDGET)

static double scale_of(GtkWidget *card) { return gdk_surface_get_scale(gtk_native_get_surface(gtk_widget_get_native(card))); }

// ---------- which part takes the pointer; the rest, shadow included, lets it through ----------

typedef enum { NOWHERE, ON_CARD, EVERYWHERE } Listen;
static void listen(const Widget *w, GtkWidget *card, Listen where) {
    double unit = widget_unit(w);
    cairo_rectangle_int_t r = { w->card.x + w->pad * unit, w->card.y + w->pad * unit, W * unit, H * unit };
    if (where == EVERYWHERE) r = (cairo_rectangle_int_t){ 0, 0, gtk_widget_get_width(card), gtk_widget_get_height(card) };
    cairo_region_t *region = where == NOWHERE ? cairo_region_create() : cairo_region_create_rectangle(&r);
    gdk_surface_set_input_region(gtk_native_get_surface(gtk_widget_get_native(card)), region);
    cairo_region_destroy(region);
}

// ---------- whole pixels ----------

static int whole(double scale) { // the fewest GTK pixels that make a whole number of screen pixels, or 0
    for (int n = 1; n <= 16; n++) if (fabs(n * scale - round(n * scale)) < .001) return n;
    return 0;
}
static graphene_rect_t snapped(double x0, double y0, double x1, double y1, int n) {
    n = MAX(n, 1);
    x0 = floor(x0 / n + .001) * n; y0 = floor(y0 / n + .001) * n;
    return GRAPHENE_RECT_INIT(x0, y0, ceil(x1 / n - .001) * n - x0, ceil(y1 / n - .001) * n - y0);
}

// ---------- the picture ----------

static void cut_strips(Drawn *d, double top, double pixel, int n) { // only where a row starts on a whole pixel
    for (int i = 0; i < d->count; i++) g_clear_pointer(&d->strips[i], gsk_render_node_unref);
    d->first_row[0] = 0;
    d->count = 1;
    for (int y = STRIP_ROWS; n && y < d->shrunk.height - STRIP_ROWS; y++) {
        double at = (top + y * pixel) / n;
        if (d->count < STRIPS && y - d->first_row[d->count - 1] >= STRIP_ROWS && fabs(at - round(at)) < .001)
            d->first_row[d->count++] = y;
    }
    d->first_row[d->count] = d->shrunk.height;
}

static void paint_rows(cairo_t *cr, const Shrunk *s, int row0, int row1) { // one unit of cr per pixel
    cairo_surface_t *image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, s->width, row1 - row0);
    guchar *to = cairo_image_surface_get_data(image);
    int stride = cairo_image_surface_get_stride(image);
    for (int y = row0; y < row1; y++) memcpy(to + (y - row0) * stride, s->pixels + y * s->width, s->width * 4);
    cairo_surface_mark_dirty(image);
    cairo_set_source_surface(cr, image, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr);
    cairo_surface_destroy(image);
}

typedef struct { int offset, length; } Span; // of the sheet's pixels
static Span strip_span(const Drawn *d, int i) { // what a strip is made of
    int from = d->first_row[i] / d->shrunk.zoom, to = MIN(ceil(d->first_row[i + 1] / d->shrunk.zoom), d->sheet.height);
    return (Span){ from * d->sheet.width, (to - from) * d->sheet.width };
}

static GskRenderNode *draw_strip(Drawn *d, int i, Point at, double pixel, int n) {
    int row0 = d->first_row[i], row1 = d->first_row[i + 1];
    graphene_rect_t r = snapped(at.x, at.y + row0 * pixel, at.x + d->shrunk.width * pixel, at.y + row1 * pixel, n);
    GskRenderNode *node = gsk_cairo_node_new(&r);
    cairo_t *cr = gsk_cairo_node_get_draw_context(node);
    shrunk_draw(&d->shrunk, &d->sheet, row0, row1);
    cairo_translate(cr, at.x, at.y + row0 * pixel);
    cairo_scale(cr, pixel, pixel);
    paint_rows(cr, &d->shrunk, row0, row1);
    cairo_destroy(cr);
    return node;
}

static void append_picture(Drawn *d, GtkSnapshot *snapshot, Point at, double pixel, int n) {
    gboolean fresh[STRIPS] = { 0 };
    for (int i = 0; i < d->count; i++) {
        Span s = strip_span(d, i);
        if (!d->strips[i] || memcmp(d->before + s.offset, d->sheet.pixels + s.offset, s.length * 4)) {
            fresh[i] = TRUE;
            g_clear_pointer(&d->strips[i], gsk_render_node_unref);
            d->strips[i] = draw_strip(d, i, at, pixel, n);
        }
        gtk_snapshot_append_node(snapshot, d->strips[i]);
    }
    for (int i = 0; i < d->count; i++) if (fresh[i]) { // only now: neighbours share a row when shrunk
        Span s = strip_span(d, i);
        memcpy(d->before + s.offset, d->sheet.pixels + s.offset, s.length * 4);
    }
}

// ---------- the words ----------

static GskRenderNode *draw_words(const Widget *w, gboolean hours, int n) {
    double unit = widget_unit(w), x = w->card.x + (w->pad + 8) * unit, y = w->card.y + (w->pad + (hours ? PIC_H : 10)) * unit;
    double width = hours || !w->model->settings.place.known ? W - 16 : TEXT_TOP_W, height = hours ? H - PIC_H : TEXT_TOP_H;
    graphene_rect_t r = snapped(x, y, x + width * unit, y + height * unit, n);
    GskRenderNode *node = gsk_cairo_node_new(&r); // shows only its part of the text
    cairo_t *cr = gsk_cairo_node_get_draw_context(node);
    cairo_translate(cr, w->card.x, w->card.y);
    cairo_scale(cr, unit, unit);
    cairo_translate(cr, w->pad, w->pad);
    text_draw(cr, w->model, widget_zoom(w));
    cairo_destroy(cr);
    return node;
}
static void append_words(Drawn *d, GtkSnapshot *snapshot, const Widget *w, gboolean refit, int n) {
    const Model *m = w->model;
    gboolean fresh = !d->words[0] || refit || d->words_hour != m->hour || d->words_revision != m->revision;
    for (int i = 0; i < 2; i++) {
        if (fresh) {
            g_clear_pointer(&d->words[i], gsk_render_node_unref);
            d->words[i] = draw_words(w, i, n);
        }
        gtk_snapshot_append_node(snapshot, d->words[i]);
    }
    d->words_hour = m->hour;
    d->words_revision = m->revision;
}

// ---------- the widget ----------

static gboolean prepare(Widget *w, GtkWidget *card) { // is the card drawn here, and where?
    GtkWidget *held = w->pointer.held;
    if (card == w->desk_area) {
        place_settle(w);
        listen(w, card, !w->aloft ? NOWHERE : held == card ? EVERYWHERE : ON_CARD);
        return w->on_desk;
    }
    w->card = (Point){ 0, 0 };
    if (w->layered) listen(w, card, w->aloft && held != card ? NOWHERE : ON_CARD);
    return w->on_window;
}

static void card_snapshot(GtkWidget *card, GtkSnapshot *snapshot) {
    Widget *w = ((Card *)card)->widget;
    Drawn *d = ((Card *)card)->drawn;
    if (!prepare(w, card)) { // with no nodes at all GTK would leave the old picture up
        cairo_destroy(gtk_snapshot_append_cairo(snapshot, &GRAPHENE_RECT_INIT(0, 0, 4, 4)));
        return;
    }
    double zoom = widget_zoom(w), unit = widget_unit(w), pixel = unit / 2 / zoom; // of the shrunk picture
    int n = whole(scale_of(card));
    View view = model_view(w->model, g_get_monotonic_time() / 1e6);
    sheet_draw(&d->sheet, w->model->renderer, &view, w->pad > 0);
    shrunk_resize(&d->shrunk, &d->sheet, zoom);
    Fit fit = { unit, w->card.x, w->card.y, d->sheet.width };
    gboolean refit = fit.unit != d->fit.unit || fit.x != d->fit.x || fit.y != d->fit.y || fit.width != d->fit.width;
    d->fit = fit;
    if (refit) cut_strips(d, w->card.y, pixel, n);
    append_picture(d, snapshot, w->card, pixel, n);
    append_words(d, snapshot, w, refit, n);
}

static void card_resized(GtkWidget *card, int width, int height, int baseline) { // a panel or the screen changed
    (void)width; (void)height; (void)baseline;
    Widget *w = ((Card *)card)->widget;
    if (card == w->desk_area && w->model->settings.placed && !w->on_desk) place_window(w);
}

static void card_class_init(CardClass *k) {
    GTK_WIDGET_CLASS(k)->snapshot = card_snapshot;
    GTK_WIDGET_CLASS(k)->size_allocate = card_resized;
}
static void card_init(Card *c) { (void)c; }

GtkWidget *card_new(Widget *w) {
    static Drawn drawn;
    Card *c = g_object_new(card_get_type(), NULL);
    c->widget = w;
    c->drawn = &drawn;
    return GTK_WIDGET(c);
}
