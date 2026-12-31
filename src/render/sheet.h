// The finished card: the picture with round corners and a shadow, and a smaller copy for the screen.
#pragma once
#include "render/renderer.h"

#define EDGE 20 // shadow around the card, in art pixels
#define SHEET_COLS (COLS + 2 * EDGE)
#define SHEET_ROWS (ROWS + 2 * EDGE)

typedef struct {
    int width, height;                         // without a shadow it is as small as the card
    guint32 pixels[SHEET_ROWS * SHEET_COLS];   // premultiplied
    // For its own use.
    int edge;                                  // what the rest was made for
    gboolean ready;
    guint32 picture[ROWS * COLS], shadow[SHEET_ROWS * SHEET_COLS];
    guint8 fresh[ROWS];
} Sheet;

void sheet_draw(Sheet *s, Renderer *r, const View *v, gboolean shadow);

// Each pixel is the average of the area it covers.
#define TAPS 4 // at 40% a pixel can touch 4 of the big ones
typedef struct {
    int width, height;
    guint32 pixels[SHEET_ROWS * SHEET_COLS];
    // For its own use: which pixels go into each column, in 256ths.
    double zoom;
    int from_width;
    guint16 start[SHEET_COLS], part[SHEET_COLS][TAPS];
} Shrunk;

void shrunk_resize(Shrunk *to, const Sheet *from, double zoom);        // zoom: .4 to 1
void shrunk_draw(Shrunk *to, const Sheet *from, int row0, int row1);   // these rows of the small one
