#include "weather/weather.h"
#include <math.h>
#include <time.h>

static struct tm *there(const Forecast *f) { time_t t = time(NULL) + f->utc_offset; return gmtime(&t); }
int hour_now(const Forecast *f) { return there(f)->tm_hour; }
int day_now(const Forecast *f) { return there(f)->tm_yday; }

static gboolean is_night(const Forecast *f, double t) { return t < f->sunrise - .5 || t > f->sunset + .7; }

Mood mood_at(const Forecast *f, int h) {
    int c = f->hours[h].code;
    Mood m = { .night = is_night(f, h) };
    m.cover = c == 0 ? .08 : c == 1 ? .3 : c == 2 ? .6 : 1;
    if (c == 45 || c == 48) m.fog = 1;
    if ((c >= 71 && c <= 77) || c == 85 || c == 86) m.snow = c == 71 || c == 77 || c == 85 ? .5 : 1;
    else if (c >= 95) m.rain = m.storm = 1;
    else if (c >= 51) m.rain = c <= 55 ? .25 : c == 61 || c == 80 || c == 56 ? .45 : c == 65 || c == 82 ? 1 : .7;
    return m;
}

const char *describe(const Forecast *f, int h) {
    int c = f->hours[h].code;
    gboolean n = is_night(f, h);
    if (c >= 95) return "Thunderstorm";
    if (c == 85 || c == 86) return "Snow showers";
    if (c >= 80) return c == 82 ? "Heavy showers" : "Showers";
    if (c >= 71) return c == 75 ? "Heavy snow" : c == 71 ? "Light snow" : "Snow";
    if (c == 66 || c == 67 || c == 56 || c == 57) return "Freezing rain";
    if (c >= 61) return c == 65 ? "Heavy rain" : c == 61 ? "Light rain" : "Rain";
    if (c >= 51) return "Drizzle";
    if (c >= 45) return "Fog";
    if (c == 3) return "Overcast";
    if (c == 2) return n ? "Some clouds" : "Bright spells";
    return n ? "Clear night" : "Sunny";
}

void clock_text(char *out, size_t n, double t, gboolean minutes, gboolean clock24) {
    int total = (int)round(t * 60), h = total / 60 % 24, m = total % 60;
    if (clock24) g_snprintf(out, n, "%02d:%02d", h, m);
    else if (minutes) g_snprintf(out, n, "%d:%02d %s", (h + 11) % 12 + 1, m, h < 12 ? "am" : "pm");
    else if (h == 12) g_strlcpy(out, "Noon", n);
    else g_snprintf(out, n, "%d %s", (h + 11) % 12 + 1, h < 12 ? "am" : "pm");
}

Light light_at(const Forecast *f, int h) {
    Mood m = mood_at(f, h);
    if (m.snow) return SNOW;
    if (m.rain) return m.storm || m.rain > .9 ? STORM : RAIN;
    if (m.fog) return FOG;
    if (m.night) return NIGHT;
    if (m.cover >= 1) return GRAY;
    if (h < f->sunrise + .8) return DAWN;
    if (h < f->sunrise + 2.8) return MORNING;
    if (h < f->sunset - 2.2) return NOON;
    if (h < f->sunset - .7) return GOLDEN;
    return DUSK;
}

gboolean dimmed_at(const Forecast *f, int h) { return is_night(f, h) && light_at(f, h) != NIGHT; }
