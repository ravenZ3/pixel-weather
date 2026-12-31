#include "app/preview.h"
#include "render/sheet.h"
#include "ui/text.h"
#include <math.h>

#define SCALE 4 // image pixels per layout unit

static void make_up(Model *m, int code, const char *scene) {
    model_init(m);
    m->settings.scene = scene_named(scene);
    m->settings.place = (Place){ .name = g_strdup("Somewhere"), .known = TRUE };
    renderer_set_scene(m->renderer, m->settings.scene);
    m->forecast.known = TRUE;
    for (int i = 0; i < 24; i++) m->forecast.hours[i] = (Hour){ 12 - 6 * cos((i - 3) / 24.0 * 2 * G_PI), code };
}

int preview_write(const char *file, double hour, int code, const char *scene) {
    static Model m;
    static Sheet sheet;
    make_up(&m, code, scene);
    model_jump(&m, CLAMP(hour, 0, 23));
    View view = model_view(&m, 12.3);
    sheet_draw(&sheet, m.renderer, &view, TRUE);

    cairo_surface_t *out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (W + EDGE) * SCALE, (H + EDGE) * SCALE);
    cairo_surface_t *art = cairo_image_surface_create_for_data((guchar *)sheet.pixels, CAIRO_FORMAT_ARGB32, sheet.width,
        sheet.height, sheet.width * 4);
    cairo_t *cr = cairo_create(out);
    cairo_scale(cr, SCALE / 2.0, SCALE / 2.0);
    cairo_set_source_surface(cr, art, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr);
    cairo_identity_matrix(cr);
    cairo_scale(cr, SCALE, SCALE);
    cairo_translate(cr, EDGE / 2, EDGE / 2);
    text_draw(cr, &m, 1);
    cairo_destroy(cr);
    cairo_surface_destroy(art);
    gboolean ok = cairo_surface_write_to_png(out, file) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(out);
    return ok;
}
