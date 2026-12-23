/* textures.h: what is painted on each atlas (256 x 128 texels, see canvas.h). */
#define N_THEMES 9
typedef struct { unsigned road, walk, curb, line, grass, grass2, plaza, plaza2, lot, sand, sand2, sea, sea2; } ground_t;
static const ground_t GROUND[N_THEMES] = {
    /* downtown */ { 0x5f6675, 0xd8d3c8, 0xaaa69d, 0xfdf6e0, 0x86cb5f, 0x78bf55, 0xe6d8bf, 0xd3c2a4, 0x747b8a, 0xf0d9a0, 0xe3c98c, 0x3fa7e0, 0x6cc3f0 },
    /* beach    */ { 0x8d8a92, 0xf7e8c8, 0xd9c39a, 0xffffff, 0x9ad96a, 0x8bcd5e, 0xffd3b4, 0xf5bd98, 0x9c98a0, 0xfbe4a6, 0xf2d58e, 0x27c3d3, 0x74e6e4 },
    /* snow     */ { 0x7f8ca6, 0xe3ecf7, 0xb4c3d9, 0xffffff, 0xf2f8ff, 0xe0ecfa, 0xcfe0f3, 0xb9cfe8, 0x93a1ba, 0xe9f2fc, 0xd9e6f5, 0x7fb9e6, 0xb4dcf5 },
    /* neon     */ { 0x2f2c55, 0x5a4f94, 0x7c6cc4, 0x5ff2ff, 0x2f7d7a, 0x287070, 0x6a4aa6, 0x7d59bd, 0x3a3568, 0x8b5fae, 0x7b52a0, 0x1b2a72, 0x3d5fd0 },
    /* canyon   */ { 0xa8856a, 0xe9c79a, 0xc79a6c, 0xfff0cf, 0xe6b877, 0xd9a562, 0xd99a6c, 0xc4845a, 0xb58f72, 0xf2cf92, 0xe4b970, 0xc96f45, 0xe08a5c },
    /* sweets   */ { 0x8d6152, 0xfff1dc, 0xffb3cf, 0xffffff, 0xb6efc4, 0x9fe3b3, 0xffd9e8, 0xffbfd8, 0xa5776a, 0xfff0c4, 0xffdf9e, 0xff9ac6, 0xffc4de },
    /* bonewood */ { 0x4a4560, 0x8a7f9c, 0x655a7c, 0xe8d8ff, 0x5a7452, 0x4c6648, 0x7a6a94, 0x685a84, 0x565070, 0x8c7a72, 0x7a6862, 0x2f2a5c, 0x5a4ca0 },
    /* dinosaur */ { 0xb08a5e, 0xd9bf86, 0xb89a62, 0xf5e6b8, 0x6fbf4a, 0x5cab3e, 0xcdb684, 0xb89e6a, 0xa8926c, 0xecd394, 0xdcbd74, 0x2f9fae, 0x6fd0c8 },
    /* the fair */ { 0x8a7fae, 0xffe9c4, 0xff9fb4, 0xffffff, 0x9adf72, 0x88d062, 0xffd9a8, 0xffb98a, 0x9c92bc, 0xffe6a8, 0xffd27e, 0x3fb4f0, 0x86d8fa },
};

/* Cells: road 0,0 64x128 (8 m by 16 m); crossing 64,0; grass 128,0; plaza 192,0;
 *        car park 64,64; sand 128,64; sea 192,64. */
static void paint_ground(int t)
{
    const ground_t *g = &GROUND[t]; int neon = t == 3, snow = t == 2, sweet = t == 5, spooky = t == 6, fair = t == 8;
    wipe(); rs = 7 + t;
    cell(0, 0, 64, 128);
    rect(0, 0, 64, 128, rgb(g->road));
    for (int k = 0; k < 26; k++) ell(10 + rnd() * 44, rnd() * 128, 3 + rnd() * 5, 5 + rnd() * 8, rgba(k & 1 ? 0xffffff : 0, .035f));
    for (int s = 0; s < 2; s++) {
        float x = s ? 53.5f : 0;
        rect(x, 0, 10.5f, 128, rgb(g->walk));
        for (int k = 0; k < 16; k++) rect(x, k * 8, 10.5f, .7f, rgba(g->curb, .55f));
        rect(s ? 53.5f : 9, 0, 1.5f, 128, rgb(g->curb));
        if (neon) rect(s ? 52.3f : 10.5f, 0, 1.2f, 128, rgb(0xff4fd8));
        if (fair) for (int k = 0; k < 16; k += 2) rect(s ? 53.5f : 9, k * 8, 1.5f, 8, rgb(0xff4f6d));      /* a kerb in stripes */
        if (snow) rrect(s ? 51 : 9.5f, -4, 3.5f, 136, 1.5f, rgb(0xf6fbff), rgb(0xf6fbff));
    }
    for (int k = 0; k < 5; k++) rrect(15 + k * 7.2f, 3, 4.4f, 13, .8f, rgb(g->line), rgb(g->line));     /* zebra crossing */
    rect(33, 20, 19, 2.2f, rgb(g->line));
    for (int k = 0; k < 6; k++) rrect(31, 29 + k * 16.6f, 2.2f, 9.5f, 1, rgb(g->line), rgb(g->line));

    cell(64, 0, 64, 64);
    rect(0, 0, 64, 64, rgb(g->road));
    for (int k = 0; k < 10; k++) ell(rnd() * 64, rnd() * 64, 4 + rnd() * 5, 4 + rnd() * 5, rgba(k & 1 ? 0xffffff : 0, .035f));
    for (int k = 0; k < 4; k++) {
        float x = k & 1 ? 64 : 0, y = k & 2 ? 64 : 0;
        disc(x, y, 12, rgb(neon ? 0xff4fd8 : g->curb)); disc(x, y, 10.6f, rgb(g->walk));
    }
    ring(32, 32, 7, 1.3f, rgba(g->line, neon ? .9f : .3f));

    cell(128, 0, 64, 64);
    rect(0, 0, 64, 64, rgb(g->grass));
    for (int k = 0; k < 9; k++) { float x = rnd() * 64, y = rnd() * 64; for (int q = 0; q < 9; q++) ell(x + (q % 3 - 1) * 64, y + (q / 3 - 1) * 64, 7 + k % 3 * 2, 5 + k % 2 * 2, rgba(g->grass2, .8f)); }
    if (spooky) for (int k = 0; k < 26; k++) {              /* dry leaves, and mist */
        static const unsigned c[4] = { 0xd9772e, 0xb8542a, 0xe0a83c, 0x8a5a3a }; float x = 4 + rnd() * 56, y = 4 + rnd() * 56, q = rnd() * 6.28f; if (k < 4) ell(x, y, 9, 4, rgba(0xc8b8ff, .1f));
        line(x, y, x + cosf(q) * 1.9f, y + sinf(q) * 1.5f, 1.7f, rgb(c[k % 4])); if (k % 3 == 0) line(x + 4, y, x + 4.6f, y - 2.6f, .8f, rgb(0x40583e));
    } else if (fair) for (int k = 0; k < 30; k++) {         /* confetti on the grass */
        static const unsigned c[5] = { 0xff5a7a, 0xffd23c, 0x5fc8ff, 0xffffff, 0xb98cff }; float x = 3 + rnd() * 58, y = 3 + rnd() * 58; rect(x, y, 1.7f, 1.3f, rgb(c[k % 5]));
    } else if (sweet) for (int k = 0; k < 26; k++) {        /* sprinkles */
        static const unsigned c[5] = { 0xff6fa8, 0xffd23c, 0x5fc8ff, 0xffffff, 0xb98cff }; float x = 3 + rnd() * 58, y = 3 + rnd() * 58, q = rnd() * 6.28f;
        line(x, y, x + cosf(q) * 2.4f, y + sinf(q) * 2.4f, 1.3f, rgb(c[k % 5]));
    } else {
        for (int k = 0; k < 16; k++) { float x = 3 + rnd() * 58, y = 3 + rnd() * 58; if (snow) disc(x, y, .9f, rgb(0xc7d9ee)); else { line(x, y, x - 1, y - 2.4f, .8f, mulc(rgb(g->grass2), .82f)); line(x, y, x + 1, y - 2.4f, .8f, mulc(rgb(g->grass2), .82f)); } }
        if (!snow) for (int k = 0; k < 7; k++) disc(3 + rnd() * 58, 3 + rnd() * 58, 1.1f, rgb(k & 1 ? 0xffffff : neon ? 0x7dffea : 0xffe066));
    }

    cell(192, 0, 64, 64);
    rect(0, 0, 64, 64, rgb(g->plaza));
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
        if ((x + y) & 1) rect(x * 16, y * 16, 16, 16, rgba(g->plaza2, .55f));
        rect(x * 16, y * 16, 16, .8f, rgba(g->plaza2, 1)); rect(x * 16, y * 16, .8f, 16, rgba(g->plaza2, 1));
    }

    cell(64, 64, 64, 64);
    rect(0, 0, 64, 64, rgb(g->lot));
    for (int k = 0; k < 10; k++) ell(rnd() * 64, rnd() * 64, 4, 3, rgba(0, .05f));
    for (int s = 0; s < 2; s++) for (int k = 0; k < 6; k++) rect(2 + k * 11.8f, s ? 40 : 2, 1.2f, 22, rgb(g->line));
    rect(2, 1.2f, 60, 1.2f, rgb(g->line)); rect(2, 61.4f, 60, 1.2f, rgb(g->line));

    cell(128, 64, 64, 64);
    rect(0, 0, 64, 64, rgb(g->sand));
    for (int k = 0; k < 7; k++) for (int x = 0; x < 64; x++) disc(x + .5f, 5 + k * 9.14f + sinf((x * 2 + k * 21) * (float)M_PI / 32) * 1.6f, .7f, rgba(g->sand2, .9f));
    for (int k = 0; k < 14; k++) disc(rnd() * 64, rnd() * 64, .7f, rgb(k & 1 ? 0xffffff : g->sand2));

    cell(192, 64, 64, 64);
    rect(0, 0, 64, 64, rgb(g->sea));
    for (int k = 0; k < 11; k++) {
        float x = 4 + rnd() * 40, y = 3 + k * 5.6f, w = 8 + rnd() * 10;
        for (float q = 0; q < w; q += .5f) disc(x + q, y + sinf(q * .7f) * .9f, .65f, rgba(g->sea2, .85f));
    }
}

/* World atlas. Four building faces of 12 x 12 m on top; shop fronts, signs and details below.
 * Walls are near white so each model's own colour tints them; at night the walls are dark and
 * the windows are bright. */
static void windows(int x, int nx, int ny, float w, float h, float r, unsigned wall, unsigned a, unsigned b, int night, int seed)
{
    cell(x, 0, 64, 64);
    rect(0, 0, 64, 64, rgb(night ? 0x5c5684 : wall));
    rs = 99 + seed;
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
        float px = (i + .5f) * 64 / nx - w / 2, py = (j + .5f) * 64 / ny - h / 2, lit = rnd();
        static const unsigned glow_c[4] = { 0xffe27a, 0xffc85a, 0x8ff4ff, 0xff9ae4 };
        col c1 = rgb(a), c2 = rgb(b);
        if (night) { c1 = c2 = lit < .62f ? rgb(glow_c[(int)(lit * 97) % 4]) : rgb(0x2b2850); }
        else if (lit < .16f) { c1 = rgb(0xfff0b8); c2 = rgb(0xffe08a); }
        rrect(px - 1, py - 1, w + 2, h + 2.4f, r + .6f, rgb(night ? 0x47416e : 0xffffff), rgb(night ? 0x47416e : 0xd9dbe6));
        rrect(px, py, w, h, r, c1, c2);
        if (!night) { const float s[4][2] = { { px + w * .15f, py + h }, { px + w * .5f, py }, { px + w * .75f, py }, { px + w * .4f, py + h } }; poly(s, 4, rgba(0xffffff, .22f)); }
    }
}
static void paint_world(int night)
{
    wipe();
    /* glass tower: continuous panes */
    cell(0, 0, 64, 64);
    rect(0, 0, 64, 64, rgb(night ? 0x3c376b : 0xdfe9f5)); rs = 5;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
        float q = rnd(); static const unsigned n[4] = { 0x8ff4ff, 0x6ad3ff, 0xffe27a, 0x2b2850 };
        col c = night ? rgb(n[(int)(q * 4)]) : lerpc(rgb(0x6fb4e6), rgb(0x9ad4f7), q);
        rect(i * 16 + 1, j * 16 + 1.2f, 14, 13, c);
        if (!night) { const float s[4][2] = { { i * 16 + 2, j * 16 + 14.2f }, { i * 16 + 8, j * 16 + 1.2f }, { i * 16 + 12, j * 16 + 1.2f }, { i * 16 + 6, j * 16 + 14.2f } }; poly(s, 4, rgba(0xffffff, .28f)); }
    }
    windows(64, 3, 4, 11, 10, 1, 0xf4f0ea, 0x5f86b4, 0x8fb7dc, night, 1);     /* flats */
    windows(128, 4, 4, 7.5f, 10.5f, 3.4f, 0xf1ece6, 0x4f6f9c, 0x86a9cf, night, 2);  /* arched */
    cell(192, 0, 64, 64);                                                       /* ribbon windows */
    rect(0, 0, 64, 64, rgb(night ? 0x5c5684 : 0xf5f3ef)); rs = 11;
    for (int j = 0; j < 4; j++) {
        rect(0, j * 16 + 4, 64, 8.4f, rgb(night ? 0x2b2850 : 0x54779f));
        for (int i = 0; i < 6; i++) { float q = rnd(); rect(i * 10.7f + .7f, j * 16 + 4.8f, 9.4f, 6.8f, night ? rgb(q < .6f ? 0xffe27a : 0x37336a) : lerpc(rgb(0x7aa6d2), rgb(0xa4cdf0), q)); }
        rect(0, j * 16 + 12.4f, 64, 1.3f, rgba(0, .12f));
    }
    /* shop front */
    cell(0, 64, 64, 32);
    rect(0, 0, 64, 32, rgb(night ? 0x6a639a : 0xffffff));
    rrect(4, 13, 36, 14, 1, rgb(night ? 0xffe9a0 : 0x7cc0ea), rgb(night ? 0xffcf70 : 0xb5e2f8));
    rect(21.4f, 13, 1.4f, 14, rgb(0xffffff));
    ell(12, 25, 4, 3, rgba(0xff8a5c, .9f)); ell(31, 25, 4, 3, rgba(0xffd34e, .9f));
    rrect(45, 11.5f, 13, 20.5f, 1, rgb(0x4a5a80), rgb(0x3d4b6e)); rrect(47, 13.5f, 9, 11, .8f, rgb(night ? 0xffe9a0 : 0xa8dcf5), rgb(night ? 0xffcf70 : 0xc9ecfb));
    for (int k = 0; k < 8; k++) { rrect(k * 8, 3, 8, 8.5f, 0, rgb(k & 1 ? 0xffffff : 0xff5a5f), rgb(k & 1 ? 0xe9e9f2 : 0xe8484e)); ell(k * 8 + 4, 11, 4, 2.4f, rgb(k & 1 ? 0xe9e9f2 : 0xe8484e)); }
    /* house front */
    cell(0, 96, 64, 32);
    rect(0, 0, 64, 32, rgb(night ? 0x6a639a : 0xffffff));
    for (int k = 0; k < 8; k++) rect(0, k * 4, 64, .6f, rgba(0, .07f));
    rrect(27, 11, 10, 21, 2, rgb(0xb5533c), rgb(0x94402e)); disc(35, 22, .9f, rgb(0xffe08a));
    for (int k = 0; k < 2; k++) { float x = k ? 44 : 7; rrect(x - 1.4f, 8.6f, 15.8f, 13.8f, 1, rgb(0xffffff), rgb(0xe4e4ee)); rrect(x, 10, 13, 11, .6f, rgb(night ? 0xffe27a : 0x6fa9d8), rgb(night ? 0xffc85a : 0xa6d5f3)); rect(x + 6, 10, 1.1f, 11, rgb(0xffffff)); rect(x, 15, 13, 1, rgb(0xffffff)); rrect(x - 1.4f, 22, 15.8f, 2.6f, .6f, rgb(0x7ccf5a), rgb(0x5fb545)); }
    /* bus side */
    cell(64, 64, 64, 32);
    rect(0, 0, 64, 32, rgb(0xffffff)); rect(0, 22, 64, 4, rgba(0, .16f));
    for (int k = 0; k < 6; k++) rrect(2.5f + k * 10.2f, 4, 8.4f, 11, 1.4f, rgb(night ? 0xffe9a0 : 0x3d567c), rgb(night ? 0xffcf70 : 0x6f94bd));
    /* the two billboards */
    cell(64, 96, 64, 32);
    vgrad(0, 0, 64, 32, rgb(0xff7a45), rgb(0xff3f6c)); disc(50, 17, 11, rgba(0xffffff, .25f)); ell(50, 19, 8, 4.4f, rgb(0x1b1038)); ring(50, 19, 0, 0, rgb(0));
    for (int k = 0; k < 4; k++) draw_letter("GULP"[k], 3 + k * 9.2f, 9, 11, 2.8f, 0, rgb(0xffffff), rgb(0xffe9c9), rgb(0));
    cell(128, 64, 32, 32);                                                      /* flat roof */
    rect(0, 0, 32, 32, rgb(night ? 0x8a83bd : 0xf0eff0)); rrect(2, 2, 28, 28, 1, rgb(night ? 0x6d669e : 0xcfcfd6), rgb(night ? 0x6d669e : 0xcfcfd6));
    rrect(6, 7, 9, 8, .8f, rgb(0xf5f5f8), rgb(0xe4e4ea)); disc(10.5f, 11, 2.8f, rgb(0x8d93a5)); rrect(18, 17, 8, 7, .8f, rgb(0xf5f5f8), rgb(0xe4e4ea)); rect(18, 19.4f, 8, .9f, rgb(0xaab0c0)); rect(18, 21.4f, 8, .9f, rgb(0xaab0c0));
    cell(160, 64, 32, 32);                                                      /* crate */
    rect(0, 0, 32, 32, rgb(0xffffff)); for (int k = 0; k < 4; k++) rect(0, k * 8, 32, 1.1f, rgba(0x6b3f16, .5f));
    line(3, 3, 29, 29, 4.6f, rgb(0xe9d9c4)); rect(0, 0, 4, 32, rgb(0xe9d9c4)); rect(28, 0, 4, 32, rgb(0xe9d9c4)); rect(0, 0, 32, 4, rgb(0xe9d9c4)); rect(0, 28, 32, 4, rgb(0xe9d9c4));
    cell(128, 96, 32, 32);                                                      /* roof tiles */
    rect(0, 0, 32, 32, rgb(0xffffff));
    for (int j = 0; j < 5; j++) { rect(0, j * 6.4f + 5, 32, 1.4f, rgba(0, .2f)); for (int i = 0; i < 6; i++) rect(i * 6.4f + (j & 1 ? 3.2f : 0), j * 6.4f, .9f, 6, rgba(0, .13f)); }
    cell(160, 96, 32, 32);                                                      /* stripes */
    for (int k = 0; k < 4; k++) rect(0, k * 8, 32, 8, rgb(k & 1 ? 0xffffff : 0xff4f58));
    cell(192, 64, 32, 32);                                                      /* neon sign: a cup */
    rect(0, 0, 32, 32, rgb(0x241c4a)); rrect(1.5f, 1.5f, 29, 29, 4, rgb(0xff4fd8), rgb(0x9a5cff)); rrect(3.4f, 3.4f, 25.2f, 25.2f, 3, rgb(0x241c4a), rgb(0x1b1538));
    line(10, 12, 11.5f, 23, 2, rgb(0x7dffea)); line(11.5f, 23, 18.5f, 23, 2, rgb(0x7dffea)); line(18.5f, 23, 20, 12, 2, rgb(0x7dffea)); line(10, 12, 20, 12, 2, rgb(0x7dffea)); ring(21.5f, 16.5f, 3, 1.7f, rgb(0x7dffea)); line(13, 5.5f, 13, 9, 1.4f, rgb(0xffe27a)); line(17, 5.5f, 17, 9, 1.4f, rgb(0xffe27a));
    cell(224, 64, 32, 32);                                                      /* poster: a star */
    vgrad(0, 0, 32, 32, rgb(0x5fd6ff), rgb(0x3b78ff)); disc(16, 16, 12, rgba(0xffffff, .22f)); star(16, 17, 10.5f, rgb(0xffe14d));
    cell(192, 96, 32, 32);                                                      /* leaves */
    rect(0, 0, 32, 32, rgb(0xf0f0f0)); rs = 3;
    for (int k = 0; k < 26; k++) { float x = rnd() * 32, y = rnd() * 32; ell(x, y, 3.4f, 2.4f, rgba(k % 3 ? 0xffffff : 0xb9c4b4, .9f)); }
    cell(224, 96, 16, 32);                                                      /* car glass */
    vgrad(0, 0, 16, 32, rgb(night ? 0x8ff4ff : 0x31476b), rgb(night ? 0x4a7bd8 : 0x5d83b0));
    cell(240, 96, 16, 32);                                                      /* plain */
    rect(0, 0, 16, 32, rgb(0xffffff));
}

/* ---- interface atlases ---- */
static const char CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?+-:/%'*<>";
#define N_CHARS ((int)sizeof CHARS - 1)
typedef struct { int x, y, w, h; float adv; } glyph;
static glyph GL_S[N_CHARS], GL_B[N_CHARS];
#define SM_CAP 9.f
#define SM_T 1.95f
#define SM_O 1.05f
#define BG_CAP 16.f
#define BG_T 3.9f
#define BG_O 1.5f
static void paint_ui(void)
{
    wipe();
    float x = 0, y = 0;
    for (int f = 0; f < 2; f++) {
        float cap = f ? BG_CAP : SM_CAP, t = f ? BG_T : SM_T, o = f ? BG_O : SM_O; int row = (int)ceilf(cap * (f ? 1.03f : 1.1f) + t + 2 * o);
        for (int k = 0; k < N_CHARS; k++) {
            letter(CHARS[k]);
            int w = (int)ceilf(gw * cap + t + 2 * o);
            if (x + w > AW) { x = 0; y += row; }
            if (y + row > AH) { fprintf(stderr, "letters do not fit\n"); exit(1); }
            cell(x, y, w, row);
            draw_letter(CHARS[k], 0, 0, cap, t, o, rgb(0xffffff), rgb(f ? 0xe6ebff : 0xffffff), rgb(0x1a1440));
            (f ? GL_B : GL_S)[k] = (glyph){ (int)x, (int)y, w, row, gw * cap + t + (f ? 1.7f : 1.15f) };
            x += w;
        }
        x = 0; y += row;
    }
    fprintf(stderr, "letters use %d of %d rows\n", (int)y, AH);
}

typedef struct { const char *name; int x, y, w, h; } art_t;
static art_t ART[40]; static int n_art;
static void art(const char *name, int x, int y, int w, int h) { ART[n_art++] = (art_t){ name, x, y, w, h }; cell(x, y, w, h); }
static void outlined(void (*f)(float, col), float w) { f(w, rgb(0x1a1440)); f(0, rgb(0xffffff)); }
static void ic_play(float e, col c) { const float p[3][2] = { { 7, 5 }, { 18.5f, 12 }, { 7, 19 } }; if (e == 0) poly(p, 3, c); for (int k = 0; k < 3; k++) line(p[k][0], p[k][1], p[(k + 1) % 3][0], p[(k + 1) % 3][1], 2.4f + 2 * e, c); }
static void ic_pause(float e, col c) { line(8, 6, 8, 18, 4 + 2 * e, c); line(16, 6, 16, 18, 4 + 2 * e, c); }
static void ic_check(float e, col c) { line(5.5f, 12.5f, 10, 17, 4 + 2 * e, c); line(10, 17, 18.5f, 7, 4 + 2 * e, c); }
static void ic_home(float e, col c) { line(4, 12, 12, 5, 3 + 2 * e, c); line(12, 5, 20, 12, 3 + 2 * e, c); rrect(6 - e, 11 - e, 12 + 2 * e, 8.5f + 2 * e, 1, c, c); if (e == 0) rect(10.4f, 14, 3.2f, 5.6f, rgb(0x1a1440)); }
static void ic_again(float e, col c) { for (int a = -40; a < 230; a += 6) { float q = a * (float)M_PI / 180; disc(12 + cosf(q) * 6.6f, 12.4f + sinf(q) * 6.6f, 1.6f + e, c); } const float p[3][2] = { { 12.6f, 9.4f }, { 20.6f, 9.6f }, { 18.6f, 2.8f } }; poly(p, 3, c); for (int k = 0; k < 3 && e > 0; k++) line(p[k][0], p[k][1], p[(k + 1) % 3][0], p[(k + 1) % 3][1], 2 * e, c); }
static void ic_gear(float e, col c) { for (int k = 0; k < 8; k++) { float q = k * (float)M_PI / 4; line(12, 12, 12 + cosf(q) * 7.6f, 12 + sinf(q) * 7.6f, 3.6f + 2 * e, c); } disc(12, 12, 6.2f + e, c); if (e == 0) disc(12, 12, 2.7f, rgb(0x1a1440)); }
static void ic_lock(float e, col c) { ring(12, 9.5f, 4.4f, 2.6f + 2 * e, c); rrect(5.5f - e, 10.5f - e, 13 + 2 * e, 9.5f + 2 * e, 2.2f, c, c); if (e == 0) { disc(12, 14.4f, 1.7f, rgb(0x1a1440)); line(12, 14.4f, 12, 17.2f, 1.6f, rgb(0x1a1440)); } }
static void ic_clock(float e, col c) { disc(12, 12, 8 + e, c); if (e == 0) { disc(12, 12, 5.8f, rgb(0x3b78ff)); line(12, 12, 12, 8, 1.8f, c); line(12, 12, 15, 13.4f, 1.8f, c); } }
static void ic_goal(float e, col c) { disc(12, 12, 8 + e, c); if (e == 0) { disc(12, 12, 6, rgb(0xff4f6d)); disc(12, 12, 3.8f, c); disc(12, 12, 1.8f, rgb(0xff4f6d)); } }
static void ic_tilt(float e, col c) { for (int k = 0; k < 4; k++) { static const float q[5][2] = { { 9, 4.5f }, { 17.5f, 7 }, { 15, 19.5f }, { 6.5f, 17 }, { 9, 4.5f } }; line(q[k][0], q[k][1], q[k + 1][0], q[k + 1][1], 2.6f + 2 * e, c); } }
static void ic_hand(float e, col c) { line(10, 6, 10, 14, 4.2f + 2 * e, c); rrect(7.9f - e, 11 - e, 11 + 2 * e, 9.4f + 2 * e, 3.4f, c, c); line(5.4f, 13, 9, 17, 3.2f + 2 * e, c); }
static void paint_art(void)
{
    wipe();
    /* the name, over a hole with a bite of city going in */
    art("LOGO", 0, 0, 176, 78);
    ell(88, 62, 78, 14, rgb(0x1a1440)); ell(88, 61.5f, 74.5f, 12, rgb(0xff4fa3)); ell(88, 62.4f, 69, 9.6f, rgb(0x120a30));
    {
        const char *w1 = "GULP", *w2 = "CITY"; float x = 15, dy[4] = { 2, 0, 1.4f, -1 };
        for (int p = 0; p < 3; p++) {
            x = 15;
            for (int k = 0; k < 4; k++) { letter(w1[k]); float w = gw * 29;
                if (p == 0) draw_letter(w1[k], x - 1, dy[k] + 5.5f, 29, 9.4f, 3.6f, rgb(0x1a1440), rgb(0x1a1440), rgb(0x1a1440));
                if (p == 1) draw_letter(w1[k], x + 2.6f, dy[k] + 7, 29, 9.4f, 0, rgb(0xd9442f), rgb(0xb82a56), rgb(0));
                if (p == 2) draw_letter(w1[k], x + 2.6f, dy[k] + 3.4f, 29, 9.4f, 0, rgb(0xffe94d), rgb(0xff8a2b), rgb(0));
                x += w + 14.4f; }
        }
        for (int p = 0; p < 3; p++) {
            x = 47;
            for (int k = 0; k < 4; k++) { letter(w2[k]); float w = gw * 17;
                if (p == 0) draw_letter(w2[k], x - 1, 45.4f, 17, 5.8f, 3, rgb(0x1a1440), rgb(0x1a1440), rgb(0x1a1440));
                if (p == 1) draw_letter(w2[k], x + 2, 47.8f, 17, 5.8f, 0, rgb(0x2b7fd6), rgb(0x2b5fc6), rgb(0));
                if (p == 2) draw_letter(w2[k], x + 2, 45.8f, 17, 5.8f, 0, rgb(0xffffff), rgb(0x9fe8ff), rgb(0));
                x += w + 11.5f; }
        }
    }
    art("GLOW", 178, 0, 40, 40); glow(20, 20, 19.5f, rgb(0xffffff), 1.4f);
    art("DISC", 220, 0, 34, 34); disc(17, 17, 16, rgb(0xffffff));
    art("RING", 178, 42, 36, 36); ring(18, 18, 15.5f, 3.2f, rgb(0xffffff));
    art("SOLID", 218, 38, 8, 8); rect(0, 0, 8, 8, rgb(0xffffff));
    art("PANEL", 228, 38, 24, 24); rrect(1, 1, 22, 22, 8, rgb(0xffffff), rgb(0xffffff));     /* nine-slice, 8 texel corners */
    art("BOMB", 218, 62, 17, 16); disc(7.6f, 9.4f, 6.4f, rgb(0x1a1440)); line(10, 5, 13, 2.6f, 4, rgb(0x1a1440)); disc(7.6f, 9.4f, 4.9f, rgb(0xff4256)); disc(6, 7.6f, 1.5f, rgb(0xffb0b8)); line(10.6f, 5, 12.4f, 3.4f, 1.8f, rgb(0xe8d8b8)); star(13.4f, 3, 3.3f, rgb(0xffd23c));
    art("BUBBLE", 236, 62, 17, 16); ring(7, 9, 5.4f, 3.6f, rgb(0x1a1440)); ring(13.4f, 3.8f, 1.8f, 3, rgb(0x1a1440)); disc(7, 9, 5.6f, rgb(0x8fe4ff)); disc(7.6f, 9.6f, 4.2f, rgb(0x54bdf0)); disc(5, 7, 1.4f, rgb(0xffffff)); disc(13.4f, 3.8f, 2.1f, rgb(0xb8f0ff));
    static void (*const F[])(float, col) = { ic_play, ic_pause, ic_check, ic_home, ic_again, ic_gear, ic_lock, ic_clock, ic_goal, ic_tilt, ic_hand };
    static const char *const N[] = { "PLAY", "PAUSE", "CHECK", "HOME", "AGAIN", "GEAR", "LOCK", "CLOCK", "GOAL", "TILT", "HAND" };
    int k = 0;
    for (; k < 11; k++) { art(N[k], k % 10 * 25, 79 + k / 10 * 24, 24, 24); outlined(F[k], 1.7f); }
    #define NEXT(n) art(n, k % 10 * 25, 79 + k / 10 * 24, 24, 24); k++
    NEXT("COIN"); disc(12, 12.6f, 10, rgb(0x1a1440)); disc(12, 12, 8.6f, rgb(0xf09a1a)); disc(12, 11.4f, 7.6f, rgb(0xffd23c)); ring(12, 11.4f, 5.4f, 1.3f, rgb(0xf5ab22)); star(12, 11.8f, 3.9f, rgb(0xfff3b0));
    NEXT("STAR"); star(12, 13.4f, 11.6f, rgb(0x1a1440)); star(12, 13, 8.6f, rgb(0xffd23c)); star(12, 12.4f, 5, rgb(0xffee9a));
    NEXT("STARO"); star(12, 13.4f, 11.6f, rgb(0x1a1440)); star(12, 13, 8.6f, rgb(0x5b5490));
    NEXT("CROWN"); { const float o[7][2] = { { 2.4f, 5.4f }, { 8, 9.6f }, { 12, 2.6f }, { 16, 9.6f }, { 21.6f, 5.4f }, { 19.6f, 20 }, { 4.4f, 20 } }, q[7][2] = { { 4.4f, 9 }, { 8.6f, 12 }, { 12, 6.2f }, { 15.4f, 12 }, { 19.6f, 9 }, { 18.2f, 18.4f }, { 5.8f, 18.4f } };
        for (int m = 0; m < 7; m++) line(o[m][0], o[m][1], o[(m + 1) % 7][0], o[(m + 1) % 7][1], 2, rgb(0x1a1440)); poly(o, 7, rgb(0x1a1440)); poly(q, 7, rgb(0xffd23c)); rect(5.8f, 15.6f, 12.4f, 2.8f, rgb(0xf5a01e)); disc(12, 13.6f, 1.4f, rgb(0xff4f6d)); }
    NEXT("CUP"); rrect(6, 2.6f, 12, 11, 4.4f, rgb(0x1a1440), rgb(0x1a1440)); ring(6.6f, 7, 3.2f, 3.6f, rgb(0x1a1440)); ring(17.4f, 7, 3.2f, 3.6f, rgb(0x1a1440)); rrect(6, 15.6f, 12, 6.4f, 2, rgb(0x1a1440), rgb(0x1a1440)); line(12, 12, 12, 18, 5, rgb(0x1a1440));
        ring(6.8f, 7, 3, 1.5f, rgb(0xf5a01e)); ring(17.2f, 7, 3, 1.5f, rgb(0xf5a01e)); rrect(7.4f, 4, 9.2f, 9, 3.6f, rgb(0xffe14d), rgb(0xffb62e)); line(12, 12, 12, 17, 2.2f, rgb(0xf5a01e)); rrect(7.4f, 17, 9.2f, 3.6f, 1.2f, rgb(0xffd23c), rgb(0xf5a01e));
    NEXT("HOLE"); ell(12, 13, 10.6f, 8.4f, rgb(0x1a1440)); ell(12, 12.6f, 9, 6.9f, rgb(0xff4fa3)); ell(12, 13.2f, 7, 5, rgb(0x120a30)); rrect(9.4f, 4.4f, 5.4f, 9, .8f, rgb(0x7fe0ff), rgb(0x3b78ff)); rect(10.6f, 6, 1.2f, 1.6f, rgb(0xffffff)); rect(12.6f, 6, 1.2f, 1.6f, rgb(0xffffff)); rect(10.6f, 9, 1.2f, 1.6f, rgb(0xffffff)); rect(12.6f, 9, 1.2f, 1.6f, rgb(0xffffff));
    NEXT("MAP"); for (int m = 0; m < 3; m++) { float a = m & 1 ? 2.4f : 0, b = m & 1 ? 0 : 2.4f; const float p[4][2] = { { 3 + m * 6.f, 4 + a }, { 9 + m * 6.f, 4 + b }, { 9 + m * 6.f, 18 + b }, { 3 + m * 6.f, 18 + a } }; for (int q = 0; q < 4; q++) line(p[q][0], p[q][1], p[(q + 1) % 4][0], p[(q + 1) % 4][1], 3.4f, rgb(0x1a1440)); }
        for (int m = 0; m < 3; m++) { float a = m & 1 ? 2.4f : 0, b = m & 1 ? 0 : 2.4f; const float p[4][2] = { { 3 + m * 6.f, 4 + a }, { 9 + m * 6.f, 4 + b }, { 9 + m * 6.f, 18 + b }, { 3 + m * 6.f, 18 + a } }; poly(p, 4, rgb(m == 0 ? 0x86d65f : m == 1 ? 0xffe08a : 0x5cc7f2)); }
    NEXT("SKULL"); disc(12, 10.4f, 9, rgb(0x1a1440)); rrect(6.4f, 13, 11.2f, 8.6f, 2, rgb(0x1a1440), rgb(0x1a1440)); disc(12, 10.4f, 7.2f, rgb(0xffffff)); rrect(8, 14, 8, 5.8f, 1.4f, rgb(0xffffff), rgb(0xffffff)); disc(9, 10.8f, 2.1f, rgb(0x1a1440)); disc(15, 10.8f, 2.1f, rgb(0x1a1440)); rect(10.4f, 16.6f, 1, 3.2f, rgb(0x1a1440)); rect(12.8f, 16.6f, 1, 3.2f, rgb(0x1a1440));
    NEXT("BOLT"); { static const float o[6][2] = { { 13.6f, 2.4f }, { 5.4f, 13 }, { 11, 13 }, { 9.4f, 21.4f }, { 18.6f, 9.6f }, { 12.8f, 9.6f } }; const float a[4][2] = { { 13.6f, 3.6f }, { 6.6f, 12.4f }, { 12.4f, 12.4f }, { 12.9f, 9.8f } }, b[4][2] = { { 11.4f, 12.4f }, { 10, 20 }, { 17.4f, 10.2f }, { 12.4f, 10.2f } };
        for (int m = 0; m < 6; m++) line(o[m][0], o[m][1], o[(m + 1) % 6][0], o[(m + 1) % 6][1], 4, rgb(0x1a1440)); poly(a, 4, rgb(0xffffff)); poly(b, 4, rgb(0xffffff)); for (int m = 0; m < 6; m++) line(o[m][0], o[m][1], o[(m + 1) % 6][0], o[(m + 1) % 6][1], 1.1f, rgb(0xffffff)); }
}
