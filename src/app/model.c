#include "app/model.h"
#include <math.h>

void model_init(Model *m) {
    *m = (Model){ .forecast = NO_FORECAST, .hour = 12, .target = 12, .digits.roll = 1, .renderer = renderer_new() };
}

void model_changed(Model *m) { m->revision++; }

void model_load_settings(Model *m) {
    settings_load(&m->settings);
    renderer_set_scene(m->renderer, m->settings.scene);
    m->city_unknown = FALSE;
    model_changed(m);
}

int model_hour(const Model *m) { return CLAMP((int)round(m->hour), 0, 23); }

void model_show_temperature(Model *m) {
    char text[8] = "";
    double c = m->forecast.hours[model_hour(m)].temp;
    if (m->forecast.known) g_snprintf(text, sizeof text, "%d", (int)round(m->settings.fahrenheit ? c * 1.8 + 32 : c));
    digits_show(&m->digits, text);
}

void model_jump(Model *m, double hour) {
    m->hour = m->target = hour;
    model_show_temperature(m);
}

gboolean model_at_rest(const Model *m) { return m->hour == m->target && m->digits.roll >= 1; }

gboolean model_step(Model *m, double seconds) {
    m->hour += (m->target - m->hour) * (1 - exp(-seconds * 8));
    if (fabs(m->target - m->hour) < .01) m->hour = m->target;
    m->digits.roll = MIN(1, m->digits.roll + seconds / .35);
    model_show_temperature(m);
    return model_at_rest(m);
}

View model_view(const Model *m, double clock) { return (View){ &m->forecast, &m->digits, m->hour, clock, m->revision }; }
