// Things that more than one scene is built from. Positions are in layout units.
#pragma once
#include "art/picture.h"

double masonry(double x, double y); // courses of blocks with thin joints
void window(Picture *pic, double x0, double y0, double w, double h); // pointed arch, bars, sill
double round_light(double x, double x0, double x1); // sun from the left; x1 is past the end
void drum(Picture *pic, double x0, double x1, double top, double base); // round tower
void ring(Picture *pic, double x0, double x1, double y0); // moulding: a lit edge and its shadow
void spire(Picture *pic, double cx, double r, double tip, double base); // shingled roof with a dark eave; cx is its middle
void wall(Picture *pic, double x0, double x1, double top, double base, double light);
void gable(Picture *pic, double c, double r, double tip, double eaves, double base); // steep front with coping stones
void shingles(Picture *pic, double x, double y, double top, double light); // one pixel of a flat roof
double along(const double (*p)[2], int n, double at); // height of an outline given as points
// Rock made of slanted slabs that lean away from the middle: lit on the upper left, a deep crack under each.
void crag(Picture *pic, const double (*edge)[2], int n, int middle);
void fir(Picture *pic, double cx, double base, double height, int m, double t);
// A mountain wall: steep faces between gullies, green on the ledges, paler toward the foot.
void mountain(Picture *pic, const double (*edge)[2], int n, int seed, double haze, double green);
// Leaves in round clumps, each lit from the upper left; the lower ones stand in front.
void tree(Picture *pic, double cx, double cy, double rx, double ry, int seed, int m);
// A boulder: a few flat faces, a bright shoulder, a dark foot, moss on top.
void boulder(Picture *pic, double cx, double cy, double rx, double ry, int seed);
void limb(Picture *pic, double x0, double y0, double x1, double y1, double w0, double w1, double sag); // a crooked branch
