// What the card shows, apart from where and how: settings, forecast, the hour, the digits.
#pragma once
#include "app/settings.h"
#include "render/renderer.h"

typedef struct {
    Settings settings;
    Forecast forecast;
    gboolean city_unknown;  // there is no city of the name in the settings
    double hour, target;    // on screen, and the one it is moving to
    Digits digits;
    Renderer *renderer;
    int revision;           // goes up with every new forecast or setting, so that what was drawn before is redone
} Model;

void model_init(Model *m);
void model_load_settings(Model *m);
void model_changed(Model *m);            // something other than the hour is new
int model_hour(const Model *m);          // the hour on screen, whole
void model_jump(Model *m, double hour);  // there at once
void model_show_temperature(Model *m);   // of the hour on screen
gboolean model_step(Model *m, double seconds); // toward the target; TRUE when there and at rest
gboolean model_at_rest(const Model *m);
View model_view(const Model *m, double clock);
