// Fetches a web address with curl, so that no network library is needed.
#pragma once
#include <glib.h>

typedef void (*Downloaded)(const char *text, gpointer data); // text is NULL if it failed

gboolean download(const char *url, Downloaded done, gpointer data, GError **error); // in the background
char *download_now(const char *url);                                                // waits; free the result
