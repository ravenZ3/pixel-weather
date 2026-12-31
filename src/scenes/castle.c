#include "art/brushes.h"
#include "scenes/scene.h"

#define SHORE 158 // where the rock meets the lake

// roof, wider collar, shaft
static void turret(Picture *pic, double c, double r, double tip, double eaves, double base, double collar) {
    double a = half(c + .5 - r - .5), b = half(c + .5 + r + .5), in = collar > 0 ? .5 : 0;
    drum(pic, a + in, b - in, eaves + 1, base);
    if (collar > 0) {
        drum(pic, a, b, eaves + 1, eaves + collar); ring(pic, a, b, eaves + collar - .5); ring(pic, a, b, eaves + 1.5);
    }
    spire(pic, c + .5, r + 1.4, tip, eaves);
}

static void build(Picture *pic) {
    // mountains on both sides, then wooded hills, then the lake
    for (double x = 0; x < W; x += .5) {
        double l = x < 14 ? 105 + fabs(x - 11) * .55 : 107 + (x - 14) * .72, r = x > 214 ? 101 + (x - 214) * .25
            : 101 + (214 - x) * .68;
        double top = MIN(l, r) + (noise(x / 3, 11) - .5) * 5 + (noise(x, 12) - .5) * 1.2;
        double second = MIN(118 + x * .33, 116 + (230 - x) * .3) + (noise(x / 5, 21) - .5) * 5 + (noise(x / .8, 22) - .5) * 1.2;
        for (double y = half(MAX(top, 0)); y < SHORE; y += .5) {
            double spine = (x < 115 ? 11 : 214) + (y - 102) * .35 + (noise(y / 4, 8) - .5) * 9;
            double gully = noise((x + y) / 4, y / 6) * .6 + noise((x - y * .6) / 1.4, y / 3 + 30) * .4;
            put(pic, x, y, FAR, (x < spine ? .85 : .42) + (gully - .5) * .6 + (y - 120) * .008);
            if (y > second) put(pic, x, y, FAR, .14 + (y - second) * .008 + (noise(x / 2, y / 2) - .5) * .12);
        }
        double woods = MIN(126 + x * .12, 124 + (230 - x) * .1);
        for (double y = half(woods + 6); y < SHORE; y += .5) put(pic, x, y, HILL, .15 + (y - woods) * .014);
    }
    for (int row = 0; row < 3; row++) for (double x = row * .7; x < W; x += 1.8) {
        double base = MIN(131 + x * .12, 129 + (230 - x) * .1) + row * 4;
        fir(pic, half(x + hash(x * 2, 60 + row)), base + 2, 7 + hash(x * 2, 61 + row) * 7, HILL, .62 - row * .2 + hash(x * 2,
            62) * .16);
    }
    box(pic, 0, W, 143, PIC_H, LAKE, 0);

    // viaduct: rail, deck, a forest of thin piers
    for (double x = 98; x < 143; x += .5) for (double y = 133; y < SHORE - .5; y += .5) {
        double bay = fmod(x - 97, 4);
        if (y < 133.5) put(pic, x, y, STONE, 1);
        else if (y < 134) put(pic, x, y, STONE, .5);
        else if (y < 136.5) put(pic, x, y, fmod(x, 1.5) == 0 ? STONE : WINDOW, fmod(x, 1.5) == 0 ? .7 : 1);
        else if (y < 137) put(pic, x, y, STONE, 1);
        else if (y < 139) put(pic, x, y, STONE, (y >= 138.5 ? .15 : .68) + masonry(x, y));
        else {
            double in = MAX(0, 1.2 - (y - 139) * .8); // pointed heads between the piers
            if (bay >= 1 - in && bay < 3 + in)
                put(pic, x, y, STONE, (bay < 1.5 ? .95 : bay < 2.5 ? .6 : .22) - (y - 139) * .012 + masonry(x, y) * .6);
            else put(pic, x, y, WINDOW, 1);
        }
    }
    static const double west[][2] = { { 23, 157 }, { 27, 150 }, { 31, 144 }, { 35, 138 }, { 37, 134 }, { 100, 134 }, { 105, 141 },
        { 109, 149 }, { 115, 158 } };
    static const double east[][2] = { { 126, 157 }, { 133, 149 }, { 138, 142 }, { 142, 135 }, { 208, 135 }, { 213, 141 },
        { 217, 147 }, { 223, 158 } };
    crag(pic, west, G_N_ELEMENTS(west), 78);
    crag(pic, east, G_N_ELEMENTS(east), 172);

    // great hall: tall narrow buttresses that end in pinnacles against the roof
    for (double y = 103; y < 116; y += .5) for (double x = half(44 - (y - 103) * 7 / 12); x < 73; x += .5)
        if (y < 104) put(pic, x, y, ROOF, y == 103 ? .05 : .95);
        else shingles(pic, x, y, 103, .9 - (y - 103) * .035 - (x - 37) * .006);
    for (int i = 0; i < 5; i++) { // dormers
        double x0 = 45 + i * 5.5, y0 = 106.5;
        for (double y = 0; y < 3; y += .5)
            for (double x = -y * .5; x <= y * .5; x += .5) put(pic, x0 + x, y0 + y - 1, ROOF, x < 0 ? 1 : .1);
        put(pic, x0, y0 + 1.5, WINDOW, hash(i, 5)); put(pic, x0, y0 + 1, WINDOW, hash(i, 5));
    }
    wall(pic, 37, 70, 116, 132, .55);
    ring(pic, 37, 70, 117); box(pic, 37, 70, 126, 126.5, STONE, .9);
    for (double x = 38; x < 70; x += 3) {
        double lamp = hash((int)x, 118);
        for (double y = 119; y < 126; y += .5)
            for (double i = 0; i < 1.5; i += .5)
                if (y > 119 || i == .5)
                    put(pic, x + i - .5, y, i == .5 && fmod(y, 2) == 1 ? ROOF : WINDOW, i == .5 && fmod(y, 2) == 1 ? .1 : lamp);
        box(pic, x - .5, x + 1, 127.5, 131, STONE, .12);
        double top = 110.5 + fmod(x, 2) * 1.5;
        for (double y = top; y < 132; y += .5) {
            put(pic, x + 1, y, STONE, y < top + 1.5 ? .8 : 1);
            if (y > top + 1) put(pic, x + 1.5, y, STONE, .72 + masonry(x, y));
            if (y > top + 2) put(pic, x + 2, y, STONE, y < 116 ? .05 : .22);
            if (y > 122) put(pic, x + .5, y, STONE, .9); // stepped foot
        }
    }
    for (double y = 104; y < 118; y += .5) {
        double x = half(73 - (y - 104) * 5 / 13);
        put(pic, x - 1, y, STONE, 1);
        put(pic, x - .5, y, STONE, .9);
        put(pic, x, y, STONE, .6); put(pic, x + .5, y, STONE, .35); put(pic, x + 1, y, STONE, .05);
    }
    turret(pic, 42, 1, 94, 100, 106, 0);
    turret(pic, 56, 1.5, 85, 99, 106, 0);
    turret(pic, 72.5, 1, 94, 100, 109, 0);
    window(pic, 42, 102.5, 1, 2); window(pic, 56, 102, 1, 2.5);

    // the great tower
    drum(pic, 75, 94, 97, 134);
    for (int row = 0; row < 7; row++) for (int i = 0; i < 5; i++) { // windows follow the curve
        double x = half(84.5 + 8.6 * sin((i - 2) * .52 + (row % 2) * .26));
        if (hash(i, row + 60) > .2 && x < 92.5) { window(pic, x, 101 + row * 3.5, x < 78 || x > 90 ? .5 : 1, 1.5); }
    }
    for (double x = 74; x < 95; x += .5) {
        put(pic, x, 115, STONE, x < 81 ? .5 : 1); if (x > 80) { put(pic, x, 115.5, STONE, .6); put(pic, x, 116, STONE, .08); }
    }
    drum(pic, 73, 96, 90, 98);
    ring(pic, 73, 96, 90.5); ring(pic, 73, 96, 95.5);
    for (int i = -4; i <= 4; i++) { double x = half(84.5 + 11 * sin(i * .33)); window(pic, x, 92, abs(i) > 3 ? .5 : 1, 2.5); }
    // corbels
    for (double x = 74; x < 95; x += .5) if (fmod(x, 1.5) < 1) put(pic, x, 97, STONE, round_light(x, 74, 95));
    else {
        put(pic, x, 97, STONE, .05); put(pic, x, 97.5, STONE, .05);
    }
    box(pic, 75, 94, 98, 98.5, STONE, .12);
    spire(pic, 84.5, 11.8, 54, 89);
    for (int row = 0; row < 7; row++) for (int i = -2; i <= 2; i++) { // little dormers in rows round the roof
        double y = 61 + row * 4, x = half(84.5 + (y - 54) / 35 * 11 * sin(i * .55 + (row % 2) * .27));
        if (mat_at(pic, x + 1, y) != ROOF || mat_at(pic, x - 1, y) != ROOF || hash(i + 9, row + 20) < .3) continue;
        put(pic, x, y - .5, ROOF, 1);
        put(pic, x + .5, y, ROOF, .05);
        put(pic, x - .5, y, ROOF, .9); put(pic, x, y, WINDOW, hash(i + 9, row)); put(pic, x, y + .5, WINDOW, hash(i + 9, row));
    }
    // a small round turret standing out from its roof
    // the shadow it throws on the shingles
    for (double y = 71; y < 83; y += .5) for (double x = 78; x < 79.5 - MAX(0, y - 78) * .5; x += .5)
        if (mat_at(pic, x, y) == ROOF) put(pic, x, y, ROOF, .1);
    // stone bracket
    for (double y = 77.5; y < 83; y += .5)
        for (double x = half(73.5 + pow((y - 77.5) / 5.5, 1.4) * 3); x < 78 - (y - 77.5) * .2; x += .5)
        put(pic, x, y, STONE, round_light(x, 73, 78.5) - .12 - (y - 77.5) * .05 - (fmod(y, 2) >= 1.5 ? .2 : 0));
    drum(pic, 73, 78.5, 71, 77.5);
    ring(pic, 72.5, 79, 76.5);
    spire(pic, 75.5, 3.3, 62, 70.5);
    window(pic, 75, 73, 1, 2.5); window(pic, 77.5, 73, .5, 2.5);

    // chapel leaning on the tower
    for (double y = 108; y < 119; y += .5)
        for (double x = half(72 - (y - 108) / 4); x < 77 - (y - 108) / 3; x += .5)
            shingles(pic, x, y, 108, y < 108.5 ? .1 : .72 - (y - 108) * .03);
    wall(pic, 69, 73, 117, 128, .7); window(pic, 70, 120, 1, 5);
    gable(pic, 77, 5, 107, 119, 128);
    // rose
    put(pic, 77, 110.5, WINDOW, .3);
    put(pic, 77.5, 110.5, WINDOW, .3); put(pic, 77, 111, WINDOW, .3); put(pic, 77.5, 111, WINDOW, .3);
    window(pic, 76, 114, 3, 12.5);
    for (int i = 0; i < 2; i++) {
        double x = i ? 82 : 72;
        box(pic, x, x + .5, 116, 128, STONE, 1);
        box(pic, x + .5, x + 1, 116.5, 128, STONE, .6);
        box(pic, x + 1, x + 1.5, 117, 128, STONE, .1); put(pic, x, 115.5, STONE, .8);
    }

    // middle court
    EACH(94, 114, 109, 117) shingles(pic, x, y, 109, y < 109.5 ? .1 : y >= 116.5 ? 0 : .78 - (y - 109) * .05);
    turret(pic, 98, 1, 103, 107, 110, 0);
    turret(pic, 109, 1, 102, 107, 111, 0);
    wall(pic, 94, 114, 117, 134, .72);
    ring(pic, 94, 114, 118);
    window(pic, 104, 121.5, 5, 9);
    window(pic, 98, 122.5, 2, 6);
    window(pic, 111, 122.5, 1, 5);
    box(pic, 94, 114, 132, 132.5, STONE, .95); box(pic, 94, 114, 132.5, 133, STONE, .3);
    turret(pic, 120, 1.4, 98, 106, 134, 0);
    window(pic, 120, 109, 1, 2);
    turret(pic, 116, 3.6, 88, 113, 134, 5);
    window(pic, 113.5, 115.5, 1, 1.5); window(pic, 116, 115.5, 1, 1.5); window(pic, 118.5, 115.5, .5, 1.5);
    window(pic, 115.5, 122, 1.5, 4); window(pic, 117, 128, 1, 3);
    wall(pic, 121, 128, 125, 134, .62);
    for (double x = 120; x < 128; x += .5) {
        put(pic, x, 124.5, GRASS, .8); put(pic, x, 125, GRASS, .4); if (fmod(x, 1.5) < .5) put(pic, x, 124, GRASS, .9);
    }
    ring(pic, 120.5, 128, 126.5);
    window(pic, 121.5, 129, 2, 4); window(pic, 124.5, 129, 2, 4);

    // the tall keep and the crowd of spires around it
    turret(pic, 131, 3.4, 98, 112, 134, 5);
    window(pic, 129, 114.5, 1, 1.5); window(pic, 131.5, 114.5, 1, 1.5);
    window(pic, 130, 120, 1, 4); window(pic, 132, 126, 1, 4);
    turret(pic, 153, 1.8, 70, 84, 112, 4);
    turret(pic, 157, 1.2, 74, 83, 112, 0);
    window(pic, 153, 86, 1, 1.5);
    drum(pic, 140, 155, 90, 134);
    for (double y = 80; y < 100; y += .5)
        for (double x = half(147 + (y - 80) / 5); x < MIN(150 + (y - 80) / 2, 154.5); x += .5)
            shingles(pic, x, y, 80, x < 148.5 + (y - 80) / 5 ? .8 : .32);
    for (double y = 91; y < 112; y += 6) {
        ring(pic, 150, 156, y); window(pic, 152, y + 2, 1, 3); window(pic, 154, y + 2, .5, 3);
    }
    gable(pic, 146, 4, 80, 88, 118);
    window(pic, 145, 86, 3, 3.5); window(pic, 146, 94, 1.5, 5); window(pic, 146, 102, 1.5, 5);
    ring(pic, 142.5, 150.5, 91);
    box(pic, 142, 142.5, 88, 118, STONE, 1);
    box(pic, 140, 141, 86, 118, STONE, .55); box(pic, 141, 142, 86, 118, STONE, .06);
    turret(pic, 141.5, 1, 81, 87, 92, 0);
    turret(pic, 159, 3.6, 85, 102, 134, 6);
    window(pic, 157, 104.5, 1, 2); window(pic, 159.5, 104.5, 1, 2);
    ring(pic, 156, 163, 117.5);
    window(pic, 158, 111, 1, 4); window(pic, 160, 121, 1, 4); window(pic, 157, 124, 1, 4);
    turret(pic, 139, 1, 104, 111, 114, 0);
    gable(pic, 139, 3, 113, 119, 134);
    window(pic, 138, 119, 3, 6); window(pic, 138, 128.5, 3, 4.5);
    ring(pic, 136.5, 142.5, 126.5);

    // east wing
    turret(pic, 178, 4, 87, 104, 134, 0);
    turret(pic, 190, 4.4, 84, 103, 134, 0);
    for (double y0 = 109; y0 < 122; y0 += 6) { ring(pic, 173.5, 183, y0); ring(pic, 185, 195, y0); }
    for (double y0 = 105.5; y0 < 130; y0 += 6) {
        window(pic, 175.5, y0, 1, 3);
        window(pic, 178, y0, 1, 3);
        window(pic, 180.5, y0, .5, 3); window(pic, 187, y0, 1, 3); window(pic, 189.5, y0, 1, 3); window(pic, 192, y0, 1, 3);
    }
    for (double y = 115; y < 124; y += .5) for (double x = half(163 - (y - 115) / 3); x < 187 + (y - 119) / 2;
        x += .5) if (x < 166 || (x > 171 && y >= 117)) {
        if (fabs(y - 117) < .4 || y == 120.5 || y >= 123.5) put(pic, x, y, ROOF, .03);
        else shingles(pic, x, y, 115, y == 121 ? 1 : .8 - (y - 115) * .03);
    }
    wall(pic, 161, 190, 124, 134, .7);
    ring(pic, 173, 189, 125);
    for (double x = 174; x < 188; x += 2) { window(pic, x, 127.5, 1, 4.5); box(pic, x + 1.5, x + 2, 127, 132.5, STONE, 1); }
    window(pic, 162, 126, 1.5, 5);
    turret(pic, 169, 1, 104, 114, 116, 0);
    gable(pic, 169, 4, 114, 121, 136);
    window(pic, 168, 120, 3, 8); window(pic, 168, 130, 3, 5.5);
    ring(pic, 164.5, 174.5, 128.5);
    turret(pic, 150, 3.7, 95, 110, 142, 6);
    window(pic, 148, 112.5, 1, 2); window(pic, 150, 112.5, 1, 2); window(pic, 152, 112.5, .5, 2);
    window(pic, 149, 119, 1, 4); window(pic, 151, 126, 1, 4); window(pic, 149, 133, 1, 4);

    // terraces along the cliff
    EACH(171, 210, 133, 137) put(pic, x, y, STONE, y < 133.5 ? 1 : y < 134 ? .8 : y < 134.5 ? .2 : y >= 136 ? .1
        : .62 + masonry(x, y));
    for (double x = 171; x < 210; x += 1.5) { put(pic, x, 132.5, STONE, .9); put(pic, x + .5, 132.5, STONE, .5); }
    fir(pic, 202, 133, 9, WOOD, .05); fir(pic, 198, 133, 5, WOOD, .2); fir(pic, 206, 133, 4, WOOD, .15);
    EACH(34, 58, 131, 135) put(pic, x, y, STONE, y < 131.5 ? .4 : y < 132.5 ? 1 : y >= 134 ? .04 : .75 + masonry(x, y));
    EACH(65, 100, 127, 134) {
        double post = fmod(x, 1.5);
        put(pic, x, y, STONE, y < 127.5 ? 1 : y < 128 ? .75 : y < 128.5 ? .1 : y < 129 ? 1 : y < 129.5 ? .7
            : y >= 133 ? .6 + masonry(x, y) : post == 0 ? .85 : post == .5 && (y == 130.5 || y == 131) ? .5 : .08);
    }
    for (double x = 73; x < 100; x += 12.5) {
        box(pic, x, x + .5, 126.5, 135, STONE, 1);
        box(pic, x + .5, x + 1.5, 126.5, 135, STONE, .7); box(pic, x + 1.5, x + 2, 127, 135, STONE, .1);
    }
    turret(pic, 61, 3, 120, 127, 139, 0);
    ring(pic, 57.5, 65.5, 128.5); window(pic, 60, 131, 1, 3); window(pic, 63, 131, 1, 3);
    // lanterns
    for (double x = 101; x < 142; x += 8) {
        box(pic, x, x + .5, 130.5, 133, ROOF, .1);
        put(pic, x, 130, WINDOW, .01); put(pic, x, 129.5, WINDOW, .01); put(pic, x + .5, 130, WINDOW, .01);
    }

    // boathouse
    EACH(82, 92, 149, 161) if (y > 153 || x > 82 + (153 - y) / 3) {
        if (y < 149.5) put(pic, x, y, ROOF, 1);
        else if (y < 153) shingles(pic, x, y, 149, .66);
        else put(pic, x, y, y < 154 ? ROOF : STONE, y < 154 ? .03 : .32 + masonry(x, y));
    }
    window(pic, 84, 155.5, 1, 2.5); window(pic, 87.5, 155.5, 1, 2.5);
    gable(pic, 94, 3, 149, 155, 161);
    window(pic, 93, 153.5, 3, 7.5);
    // jetty
    box(pic, 97, 104, 158, 158.5, STONE, .7); for (double x = 98; x < 104; x += 2) box(pic, x, x + .5, 158.5, 160, ROOF, .1);

    // our side of the lake
    for (double x = 0; x < W; x += .5) {
        double edge = PIC_H - 14 * (1 - smooth(x / 70)) - 12 * smooth((x - 165) / 65) - 1 + noise(x / 2, 90);
        for (double y = half(edge); y < PIC_H; y += .5) put(pic, x, y, FRONT, 0);
        if (x < 60 || x > 174) for (int n = 0; n < 2; n++) if (speck(x, 20 + n) > -.1) {
            double lean = speck(x, 40 + n) * .9, len = 2 + hash((int)(x * 2), 30 + n) * 8;
            for (double i = 0; i < len; i += .5) put(pic, x + lean * i * i / len, edge - i, FRONT, 0);
        }
    }
    static const double firs[][3] = { { 8, 174, 44 }, { 22, 175, 27 }, { 33, 176, 13 }, { 221, 175, 45 }, { 207, 176, 29 },
        { 197, 177, 13 } };
    for (guint i = 0; i < G_N_ELEMENTS(firs); i++) fir(pic, firs[i][0], firs[i][1], firs[i][2], FRONT, 0);
}

static Point sun(double k) { return (Point){ 28 + 92 * sin(k * G_PI / 2), 101 - 66 * sin(k * G_PI) }; }

const Scene castle = {
    .name = "castle",
    .horizon = 143, .shore = SHORE, .mist_row = 151, .fog_row = 146,
    .rings_top = 161, .rings_depth = 17,
    .mirror = MIRROR_LAKE, .metal_glow = .03,
    .build = build, .sun = sun, .moon = moon_overhead,
};
