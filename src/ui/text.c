#include "ui/text.h"
#include "art/layout.h"
#include <math.h>

#define FONT "Inter, SF Pro Text, Cantarell, Noto Sans, Sans"

static void set_color(cairo_t *cr, guint32 c, double alpha) {
    cairo_set_source_rgba(cr, (c >> 16 & 255) / 255.0, (c >> 8 & 255) / 255.0, (c & 255) / 255.0, alpha);
}

static PangoLayout *layout(cairo_t *cr, const char *s, double size) {
    PangoLayout *l = pango_cairo_create_layout(cr);
    PangoFontDescription *d = pango_font_description_from_string(FONT);
    pango_font_description_set_absolute_size(d, size * PANGO_SCALE);
    pango_layout_set_font_description(l, d);
    pango_layout_set_text(l, s, -1);
    pango_font_description_free(d);
    return l;
}
static void show(cairo_t *cr, PangoLayout *l, double x, double y) { cairo_move_to(cr, x, y); pango_cairo_show_layout(cr, l); }
static double above_baseline(PangoLayout *l) { return pango_layout_get_baseline(l) / (double)PANGO_SCALE; }

// Starts at x, on the baseline y, and is cut off at a width. The shade keeps light text readable on fog and snow.
static void line(cairo_t *cr, const char *s, double x, double y, double size, double width, guint32 ink, guint32 shade) {
    PangoLayout *l = layout(cr, s, size);
    pango_layout_set_width(l, width * PANGO_SCALE);
    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    y -= above_baseline(l);
    set_color(cr, shade, .3); show(cr, l, x, y + 1);
    set_color(cr, shade, .55); show(cr, l, x + .5, y + .5);
    set_color(cr, ink, 1); show(cr, l, x, y);
    g_object_unref(l);
}
static void label(cairo_t *cr, const char *s, double middle, double y, double size, guint32 ink) { // stays on the card
    PangoLayout *l = layout(cr, s, size);
    int w;
    pango_layout_get_size(l, &w, NULL);
    double x = CLAMP(middle - w / 2.0 / PANGO_SCALE, 8, W - 8 - w / (double)PANGO_SCALE);
    set_color(cr, ink, 1);
    show(cr, l, x, y - above_baseline(l));
    g_object_unref(l);
}

static const char *title(const Model *m) {
    const Settings *s = &m->settings;
    return s->place.known ? s->place.name : s->wanted ? s->wanted : m->city_unknown ? "City not found" : "No place set";
}

static void subtitle(const Model *m, int hour, char *out, size_t n) { // the weather, or what is missing
    const Settings *s = &m->settings;
    const Forecast *f = &m->forecast;
    char at[32];
    gboolean clear = mood_at(f, hour).cover < 1;
    if (!s->place.known)
        g_strlcpy(out, s->wanted ? "Looking it up" : m->city_unknown ? "Check city= in the settings"
            : "pixel-weather --place CITY", n);
    else if (!f->known) g_strlcpy(out, "Waiting for forecast", n);
    else if (clear && fabs(hour - f->sunset) < .6) {
        clock_text(at, sizeof at, f->sunset, TRUE, s->clock24);
        g_snprintf(out, n, "Sunset %s", at);
    } else if (clear && fabs(hour - f->sunrise) <= .5) {
        clock_text(at, sizeof at, f->sunrise, TRUE, s->clock24);
        g_snprintf(out, n, "Sunrise %s", at);
    } else g_strlcpy(out, describe(f, hour), n);
}

void text_draw(cairo_t *cr, const Model *m, double zoom) {
    double big = 1 + (1 - zoom) * .55; // small print shrinks less than the picture
    int hour = model_hour(m);
    char s[64];
    const guint32 *ink = renderer_inks(m->renderer, light_at(&m->forecast, hour));
    double width = m->settings.place.known ? 104 : W - 32; // stops before the digits, if there are any
    line(cr, title(m), 16, 22, 10.8 * big, width, ink[3], ink[0]);
    subtitle(m, hour, s, sizeof s);
    line(cr, s, 16, 34.5 + (big - 1) * 12, 8.2 * big, width, ink[3], ink[0]);

    clock_text(s, sizeof s, hour, FALSE, m->settings.clock24);
    label(cr, s, CHART_X + 2.5 + m->hour * CHART_STEP, 191.5, 8.4 * big, ink[3]);
    for (int i = 0; i < 24; i += 6) {
        clock_text(s, sizeof s, i, FALSE, m->settings.clock24);
        label(cr, s, CHART_X + i * CHART_STEP + (i ? 2.5 : 8), 230.5, 6.6 * big, ink[2]);
    }
}
