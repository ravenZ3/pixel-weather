#include "scenes/scene.h"
#include <string.h>

extern const Scene coast, castle, rivendale, fuji, paris, san_francisco, da_nang;
static const Scene *const scenes[] = { &coast, &castle, &rivendale, &fuji, &paris, &san_francisco, &da_nang }; // the first is the default

const Scene *scene_at(guint i) { return i < G_N_ELEMENTS(scenes) ? scenes[i] : NULL; }

const Scene *scene_named(const char *name) {
    for (guint i = 0; name && i < G_N_ELEMENTS(scenes); i++)
        if (!strcmp(name, scenes[i]->name) || !g_strcmp0(name, scenes[i]->old_name)) return scenes[i];
    return scenes[0];
}

Point moon_overhead(double k) { return (Point){ 30 + k * 90, 74 - 24 * sin(k * G_PI) }; }
