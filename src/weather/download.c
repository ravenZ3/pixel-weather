#include "weather/download.h"
#include <gio/gio.h>

typedef struct { Downloaded done; gpointer data; } Waiting;

static GSubprocess *curl(const char *url, GError **error) {
    return g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, error, "curl", "-sf", "--max-time", "20", url, NULL);
}

static void finished(GObject *process, GAsyncResult *result, gpointer waiting) {
    Waiting *w = waiting;
    char *text = NULL;
    g_subprocess_communicate_utf8_finish(G_SUBPROCESS(process), result, &text, NULL, NULL);
    w->done(text, w->data);
    g_free(text);
    g_free(w);
}

gboolean download(const char *url, Downloaded done, gpointer data, GError **error) {
    GSubprocess *p = curl(url, error);
    if (!p) return FALSE;
    Waiting *w = g_new(Waiting, 1);
    *w = (Waiting){ done, data };
    g_subprocess_communicate_utf8_async(p, NULL, NULL, finished, w);
    g_object_unref(p);
    return TRUE;
}

char *download_now(const char *url) {
    char *text = NULL;
    GSubprocess *p = curl(url, NULL);
    if (p) g_subprocess_communicate_utf8(p, NULL, NULL, &text, NULL, NULL);
    g_clear_object(&p);
    return text;
}
