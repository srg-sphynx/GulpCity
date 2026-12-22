/* ui.h: menus and in-game display. Positions are in points: the screen is always 240 wide
 * (or 432 high on something squatter), whatever its pixels. Shapes come from the art atlas
 * and letters from another, so letters are queued and drawn at the end of each layer. */
static struct {
    float s, w, h;                          /* pixels per point; size in points */
    int down, was, x, y, px, py, tap;       /* finger, where it went down, and whether it just lifted there */
    struct { float x, y, k; uint32_t c; const char *t; uint8_t font, align; float a; } q[72]; int nq;
    char text[1400]; int nt;
} ui;
enum { LEFT, MID, RIGHT };
#define INK   0x1a1440
#define WHITE 0xffffff

static const char *str(const char *f, int v)            /* f with %d replaced, and %% made % */
{
    char *o = &ui.text[ui.nt], b[12]; int n = 0, k = 0, neg = v < 0;
    if (ui.nt > (int)sizeof ui.text - 60) return "";
    for (; *f && k < 44; f++) {
        if (f[0] == '%' && f[1] == '%') { o[k++] = '%'; f++; }
        else if (f[0] == '%' && f[1] == 'd') { unsigned u = neg ? (unsigned)-v : (unsigned)v; n = 0; do { b[n++] = (char)('0' + u % 10); u /= 10; } while (u); if (neg) o[k++] = '-'; while (n) o[k++] = b[--n]; f++; }
        else o[k++] = *f;
    }
    o[k++] = 0; ui.nt += k; return o;
}
static const char *clock_text(float left) { int s = (int)(left + .999f); return str(s % 60 < 10 ? str("%d:0%%d", s / 60) : str("%d:%%d", s / 60), s % 60); }
static int glyph_of(char c) { for (int k = 0; GLYPHS[k]; k++) if (GLYPHS[k] == c) return k; return -1; }
static float text_w(const char *t, int font, float k) { float w = 0; for (; *t; t++) { int i = glyph_of(*t); w += i < 0 ? (font ? 7.f : 4.4f) : (float)(font ? FONT1 : FONT0)[i].adv * .25f; } return w * k; }
/* y is the middle of the line; font 0 small, 1 large; k scales it */
static void text(float x, float y, int font, float k, uint32_t c, float a, int align, const char *t)
{
    if (ui.nq == 72 || a <= .02f || !*t) return;
    ui.q[ui.nq].x = x; ui.q[ui.nq].y = y; ui.q[ui.nq].k = k; ui.q[ui.nq].c = c; ui.q[ui.nq].t = t; ui.q[ui.nq].font = (uint8_t)font; ui.q[ui.nq].align = (uint8_t)align; ui.q[ui.nq++].a = a;
}
static void text_fit(float x, float y, int font, float k, float max, uint32_t c, int align, const char *t) { float w = text_w(t, font, 1); text(x, y, font, w * k > max ? max / w : k, c, 1, align, t); }
static void layer(void)
{
    r_state(TEX_UI, 1, 0);
    for (int n = 0; n < ui.nq; n++) {
        const glyph_t *f = ui.q[n].font ? FONT1 : FONT0; float k = ui.q[n].k * ui.s, x = ui.q[n].x * ui.s, w = text_w(ui.q[n].t, ui.q[n].font, k), h = f[0].h * k, y = ui.q[n].y * ui.s - h * .5f; uint32_t c = hex(ui.q[n].c, ui.q[n].a);
        if (ui.q[n].align == MID) x -= w * .5f; else if (ui.q[n].align == RIGHT) x -= w;
        if (k == 1.f) { x = (float)(int)(x + .5f); y = (float)(int)(y + .5f); }       /* texel for pixel: sharpest */
        for (const char *t = ui.q[n].t; *t; t++) {
            int i = glyph_of(*t); if (i < 0) { x += (ui.q[n].font ? 7.f : 4.4f) * k; continue; }
            r_quad2(x, y, f[i].w * k, h, f[i].x, f[i].y, f[i].x + f[i].w, f[i].y + f[i].h, c, c);
            x += (float)f[i].adv * .25f * k;
        }
    }
    ui.nq = 0;
    r_state(TEX_ART, 1, 0);
}
static void pic(int id, float cx, float cy, float w, float h, uint32_t c, float a)
{
    const art_t *p = &ART[id]; uint32_t q = hex(c, a);
    r_quad2((cx - w / 2) * ui.s, (cy - h / 2) * ui.s, w * ui.s, h * ui.s, p->x, p->y, p->x + p->w, p->y + p->h, q, q);
}
static void icon(int id, float cx, float cy, float k) { pic(id, cx, cy, ART[id].w * k, ART[id].h * k, WHITE, 1); }
static void fill(float x, float y, float w, float h, uint32_t top, uint32_t bot, float a)
{
    const art_t *p = &ART[A_SOLID]; r_quad2(x * ui.s, y * ui.s, w * ui.s, h * ui.s, p->x + 2, p->y + 2, p->x + 6, p->y + 6, hex(top, a), hex(bot, a));
}
/* Rounded box with corners of radius c: three slices when it is low, nine when it is not. */
static void slab(float x, float y, float w, float h, float c, uint32_t top, uint32_t bot, float a)
{
    const art_t *p = &ART[A_PANEL]; float u[4] = { p->x + .5f, p->x + 11, p->x + 13, p->x + 23.5f }, v[4] = { p->y + .5f, p->y + 11, p->y + 13, p->y + 23.5f }, X[4], Y[4]; int low;
    c = minf(c * 1.3f, minf(w, h) * .5f); low = h <= c * 2.02f;
    X[0] = x; X[1] = x + c; X[2] = x + w - c; X[3] = x + w; Y[0] = y; Y[1] = y + c; Y[2] = y + h - c; Y[3] = y + h;
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        float t0 = (Y[j] - y) / h, t1 = (Y[j + 1] - y) / h, y0 = Y[j], y1 = Y[j + 1], v0 = v[j], v1 = v[j + 1];
        if (low) { if (j) continue; y1 = Y[3]; v1 = v[3]; t1 = 1; }
        if (X[i + 1] - X[i] < .4f || y1 - y0 < .4f) continue;
        r_quad2(X[i] * ui.s, y0 * ui.s, (X[i + 1] - X[i]) * ui.s, (y1 - y0) * ui.s, u[i], v0, u[i + 1], v1, hex(mixhex(top, bot, t0), a), hex(mixhex(top, bot, t1), a));
    }
}
static int inside(int px, int py, float x, float y, float w, float h) { float X = (float)px / ui.s, Y = (float)py / ui.s; return X >= x - 3 && X <= x + w + 3 && Y >= y - 3 && Y <= y + h + 3; }
static int hit(float x, float y, float w, float h) { return ui.tap && inside(ui.x, ui.y, x, y, w, h) && inside(ui.px, ui.py, x, y, w, h); }
static int held(float x, float y, float w, float h) { return ui.down && inside(ui.x, ui.y, x, y, w, h) && inside(ui.px, ui.py, x, y, w, h); }
/* A chunky button. label and icon may be missing. */
static int button(float x, float y, float w, float h, uint32_t c, int ic, int font, const char *label)
{
    float d = held(x, y, w, h) ? 2.4f : 0, r = minf(h * .5f, 13), tw = label ? text_w(label, font, 1) : 0, iw = ic >= 0 ? (h > 40 ? 26.f : 20.f) : 0, gap = ic >= 0 && label ? 3 : 0, k = 1, full;
    if (tw > 0 && tw + iw + gap > w - 12) k = (w - 12 - iw - gap) / tw;
    full = tw * k + iw + gap;
    slab(x - 2, y - 2, w + 4, h + 6.4f, r + 1.6f, INK, INK, 1);
    slab(x, y + d + 1, w, h + 1.6f - d, r, mixhex(c, 0x000030, .3f), mixhex(c, 0x000030, .3f), 1);
    slab(x, y + d, w, h - 1.6f, r, mixhex(c, WHITE, .28f), c, 1);
    if (ic >= 0) { float z = iw / 24.f; icon(ic, x + w / 2 - full / 2 + iw / 2, y + d + h / 2 - .8f, z); }
    if (label) text(x + w / 2 - full / 2 + iw + gap, y + d + h / 2 - .8f, font, k, WHITE, 1, LEFT, label);
    return hit(x, y, w, h);
}
static void panel(float x, float y, float w, float h, uint32_t c) { slab(x - 2, y - 2, w + 4, h + 5, 13, INK, INK, .95f); slab(x, y, w, h, 12, mixhex(c, WHITE, .1f), c, 1); }
static void bar(float x, float y, float w, float h, float f, uint32_t c)
{
    slab(x, y, w, h, h / 2, INK, INK, .85f);
    f = clampf(f, 0, 1); if (f > .02f) slab(x + 1.5f, y + 1.5f, maxf(h - 3, (w - 3) * f), h - 3, h / 2, mixhex(c, WHITE, .4f), c, 1);
}
/* a hole design, flat; draws in the world texture, so call it between layers */
static void skin_pic(int skin, float x, float y, float r, float t, int n)
{
    rm.flat = 1; rm.sx = x * ui.s; rm.sy = y * ui.s; rm.rx = r * ui.s; rm.ry = r * .82f * ui.s;
    ring_shape(skin, n, t, .24f);
}
