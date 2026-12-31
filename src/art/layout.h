// Sizes shared by everything that draws. A layout unit is 1/230 of the card's width; every unit is 2x2 art pixels.
#pragma once

#define W 230 // the card, in layout units
#define H 235
#define COLS (W * 2) // the same in art pixels
#define ROWS (H * 2)
#define SKY_H 125 // the sky ends above this row
#define PIC_H 181 // height of the picture; below is the chart
#define PIC_ROWS (PIC_H * 2)

#define CHART_X 16.5
#define CHART_STEP 8.4
#define CHART_Y 221
