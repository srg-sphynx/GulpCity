/* canvas.h: a small vector painter for the texture atlases. Coordinates are atlas texels;
 * everything is painted at SS times that size and averaged down, so the same drawing can be
 * exported larger for a denser screen. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define AW 256
#define AH 128
#define SS 8
typedef struct { float r, g, b, a; } col;
static col C[AH * SS][AW * SS];
static float cx0, cy0, cx1, cy1, ox, oy;

static col rgb(unsigned h) { return (col){ (h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, 1 }; }
static col rgba(unsigned h, float a) { col c = rgb(h); c.a = a; return c; }
static col lerpc(col a, col b, float t) { return (col){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t }; }
static col mulc(col a, float k) { a.r = fminf(1, a.r * k); a.g = fminf(1, a.g * k); a.b = fminf(1, a.b * k); return a; }
static void over(col *d, col s)                 /* straight alpha */
{
    float a = s.a + d->a * (1 - s.a);
    if (a <= 0) return;
    d->r = (s.r * s.a + d->r * d->a * (1 - s.a)) / a;
    d->g = (s.g * s.a + d->g * d->a * (1 - s.a)) / a;
    d->b = (s.b * s.a + d->b * d->a * (1 - s.a)) / a;
    d->a = a;
}
static void wipe(void) { memset(C, 0, sizeof C); cx0 = cy0 = ox = oy = 0; cx1 = AW; cy1 = AH; }
/* Draw into one cell: its corner becomes the origin and nothing leaves it. */
static void cell(float x, float y, float w, float h) { ox = cx0 = x; oy = cy0 = y; cx1 = x + w; cy1 = y + h; }

#define EACH(l, t, r, b) \
    for (int j = (int)(fmaxf(cy0, (t) + oy) * SS), je = (int)ceilf(fminf(cy1, (b) + oy) * SS); j < je; j++) \
    for (int i = (int)(fmaxf(cx0, (l) + ox) * SS), ie = (int)ceilf(fminf(cx1, (r) + ox) * SS); i < ie; i++)
#define PX ((i + .5f) / SS - ox)
#define PY ((j + .5f) / SS - oy)

static void rect(float x, float y, float w, float h, col c) { EACH(x, y, x + w, y + h) if (PX >= x && PX < x + w && PY >= y && PY < y + h) over(&C[j][i], c); }
static void vgrad(float x, float y, float w, float h, col a, col b) { EACH(x, y, x + w, y + h) if (PX >= x && PX < x + w && PY >= y && PY < y + h) over(&C[j][i], lerpc(a, b, (PY - y) / h)); }
static float rrd(float px, float py, float x, float y, float w, float h, float r)
{
    float qx = fabsf(px - x - w / 2) - w / 2 + r, qy = fabsf(py - y - h / 2) - h / 2 + r;
    return hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - r;
}
static void rrect(float x, float y, float w, float h, float r, col a, col b)
{ EACH(x, y, x + w, y + h) if (rrd(PX, PY, x, y, w, h, r) <= 0) over(&C[j][i], lerpc(a, b, (PY - y) / h)); }
static void ell(float x, float y, float rx, float ry, col c)
{ EACH(x - rx, y - ry, x + rx, y + ry) { float a = (PX - x) / rx, b = (PY - y) / ry; if (a * a + b * b <= 1) over(&C[j][i], c); } }
static void disc(float x, float y, float r, col c) { ell(x, y, r, r, c); }
static void ring(float x, float y, float r, float t, col c)
{ EACH(x - r - t, y - r - t, x + r + t, y + r + t) if (fabsf(hypotf(PX - x, PY - y) - r) <= t / 2) over(&C[j][i], c); }
static void glow(float x, float y, float r, col c, float p)     /* soft round blob */
{ EACH(x - r, y - r, x + r, y + r) { float d = hypotf(PX - x, PY - y) / r; if (d < 1) { col k = c; k.a *= powf(1 - d * d, p); over(&C[j][i], k); } } }
static float segd(float px, float py, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, t = l > 0 ? ((px - ax) * dx + (py - ay) * dy) / l : 0;
    t = fminf(1, fmaxf(0, t));
    return hypotf(px - ax - dx * t, py - ay - dy * t);
}
static void line(float ax, float ay, float bx, float by, float w, col c)
{
    EACH(fminf(ax, bx) - w, fminf(ay, by) - w, fmaxf(ax, bx) + w, fmaxf(ay, by) + w)
        if (segd(PX, PY, ax, ay, bx, by) <= w / 2) over(&C[j][i], c);
}
static void poly(const float (*p)[2], int n, col c)
{
    float l = 1e9, t = 1e9, r = -1e9, b = -1e9;
    for (int k = 0; k < n; k++) { l = fminf(l, p[k][0]); r = fmaxf(r, p[k][0]); t = fminf(t, p[k][1]); b = fmaxf(b, p[k][1]); }
    EACH(l, t, r, b) {
        int in = 0; float x = PX, y = PY;
        for (int k = 0, m = n - 1; k < n; m = k++)
            if ((p[k][1] > y) != (p[m][1] > y) && x < (p[m][0] - p[k][0]) * (y - p[k][1]) / (p[m][1] - p[k][1]) + p[k][0]) in = !in;
        if (in) over(&C[j][i], c);
    }
}
static void star(float x, float y, float r, col c)
{
    float p[10][2];
    for (int k = 0; k < 10; k++) { float a = -M_PI / 2 + k * M_PI / 5, q = k & 1 ? r * .47f : r; p[k][0] = x + cosf(a) * q; p[k][1] = y + sinf(a) * q; }
    poly((const float (*)[2])p, 10, c);
}
/* repeatable pseudo-random numbers for texture detail */
static unsigned rs;
static float rnd(void) { rs = rs * 1664525u + 1013904223u; return (rs >> 8 & 0xffff) / 65536.f; }

/* average down by an integer number of texels per output pixel (1 = full atlas size) */
static col sample(int x, int y, int step)
{
    col s = { 0 }; int n = SS * step;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { col c = C[y * n + j][x * n + i]; s.r += c.r * c.a; s.g += c.g * c.a; s.b += c.b * c.a; s.a += c.a; }
    if (s.a > 0) { s.r /= s.a; s.g /= s.a; s.b /= s.a; } else s.r = s.g = s.b = 1;
    s.a /= n * n;
    return s;
}

/* ---- the lettering: rounded strokes, designed here, no font file involved ---- */
typedef struct { float ax, ay, bx, by; } seg;
static seg G[96]; static int gn; static float gw;
static void L(float ax, float ay, float bx, float by) { G[gn++] = (seg){ ax, ay, bx, by }; }
static void A(float x, float y, float rx, float ry, float a0, float a1)
{
    int n = 18; float px = 0, py = 0;
    for (int k = 0; k <= n; k++) {
        float a = (a0 + (a1 - a0) * k / n) * (float)M_PI / 180, qx = x + cosf(a) * rx, qy = y + sinf(a) * ry;
        if (k) L(px, py, qx, qy);
        px = qx; py = qy;
    }
}
static void letter(char c)
{
    gn = 0; gw = .66f;
    switch (c) {
    case 'A': gw = .8f; L(0,1,.4f,0); L(.4f,0,.8f,1); L(.16f,.67f,.64f,.67f); break;
    case 'B': L(0,0,0,1); L(0,0,.36f,0); A(.36f,.24f,.24f,.24f,-90,90); L(.36f,.48f,0,.48f); A(.38f,.74f,.28f,.26f,-90,90); L(.38f,1,0,1); break;
    case 'C': gw = .74f; A(.42f,.5f,.42f,.5f,-48,-312); break;
    case 'D': gw = .72f; L(0,0,0,1); L(0,0,.24f,0); A(.24f,.5f,.48f,.5f,-90,90); L(.24f,1,0,1); break;
    case 'E': gw = .56f; L(0,0,0,1); L(0,0,.56f,0); L(0,.49f,.48f,.49f); L(0,1,.56f,1); break;
    case 'F': gw = .54f; L(0,0,0,1); L(0,0,.54f,0); L(0,.51f,.46f,.51f); break;
    case 'G': gw = .82f; A(.42f,.5f,.42f,.5f,-48,-360); L(.84f,.52f,.5f,.52f); break;
    case 'H': gw = .7f; L(0,0,0,1); L(.7f,0,.7f,1); L(0,.49f,.7f,.49f); break;
    case 'I': gw = 0; L(0,0,0,1); break;
    case 'J': gw = .5f; L(.5f,0,.5f,.72f); A(.24f,.72f,.26f,.28f,0,165); break;
    case 'K': gw = .66f; L(0,0,0,1); L(.62f,0,0,.58f); L(.24f,.36f,.66f,1); break;
    case 'L': gw = .52f; L(0,0,0,1); L(0,1,.52f,1); break;
    case 'M': gw = .92f; L(0,1,.04f,0); L(.04f,0,.46f,.66f); L(.46f,.66f,.88f,0); L(.88f,0,.92f,1); break;
    case 'N': gw = .72f; L(0,1,0,0); L(0,0,.72f,1); L(.72f,1,.72f,0); break;
    case 'O': gw = .88f; A(.44f,.5f,.44f,.5f,0,360); break;
    case 'P': gw = .64f; L(0,0,0,1); L(0,0,.34f,0); A(.34f,.29f,.3f,.29f,-90,90); L(.34f,.58f,0,.58f); break;
    case 'Q': gw = .88f; A(.44f,.5f,.44f,.5f,0,360); L(.56f,.7f,.84f,1.02f); break;
    case 'R': gw = .66f; L(0,0,0,1); L(0,0,.34f,0); A(.34f,.28f,.3f,.28f,-90,90); L(.34f,.56f,0,.56f); L(.32f,.56f,.66f,1); break;
    case 'S': gw = .64f; A(.32f,.255f,.29f,.255f,-28,-270); A(.32f,.755f,.32f,.245f,-90,148); break;
    case 'T': gw = .7f; L(0,0,.7f,0); L(.35f,0,.35f,1); break;
    case 'U': gw = .7f; L(0,0,0,.64f); A(.35f,.64f,.35f,.36f,180,0); L(.7f,.64f,.7f,0); break;
    case 'V': gw = .76f; L(0,0,.38f,1); L(.38f,1,.76f,0); break;
    case 'W': gw = 1.06f; L(0,0,.24f,1); L(.24f,1,.53f,.3f); L(.53f,.3f,.82f,1); L(.82f,1,1.06f,0); break;
    case 'X': gw = .7f; L(0,0,.7f,1); L(.7f,0,0,1); break;
    case 'Y': gw = .72f; L(0,0,.36f,.5f); L(.72f,0,.36f,.5f); L(.36f,.5f,.36f,1); break;
    case 'Z': gw = .64f; L(0,0,.64f,0); L(.64f,0,0,1); L(0,1,.64f,1); break;
    case '0': gw = .72f; A(.36f,.5f,.36f,.5f,0,360); break;
    case '1': gw = .28f; L(0,.2f,.26f,0); L(.26f,0,.26f,1); break;
    case '2': gw = .64f; A(.32f,.3f,.31f,.3f,-165,35); L(.574f,.472f,0,1); L(0,1,.64f,1); break;
    case '3': gw = .64f; A(.3f,.255f,.28f,.255f,-150,90); A(.3f,.745f,.33f,.255f,-90,150); break;
    case '4': gw = .72f; L(.52f,1,.52f,0); L(.52f,0,0,.68f); L(0,.68f,.72f,.68f); break;
    case '5': gw = .64f; L(.58f,0,.1f,0); L(.1f,0,.05f,.47f); A(.31f,.68f,.32f,.32f,-142,145); break;
    case '6': gw = .66f; A(.33f,.67f,.33f,.33f,0,360); A(.62f,.67f,.62f,.67f,180,262); break;
    case '7': gw = .62f; L(0,0,.62f,0); L(.62f,0,.2f,1); break;
    case '8': gw = .66f; A(.33f,.25f,.26f,.25f,0,360); A(.33f,.74f,.33f,.26f,0,360); break;
    case '9': gw = .66f; A(.33f,.33f,.33f,.33f,0,360); A(.04f,.33f,.62f,.67f,0,82); break;
    case '.': gw = .02f; L(0,1,.02f,1); break;
    case ',': gw = .08f; L(.08f,.96f,0,1.14f); break;
    case '!': gw = .02f; L(0,0,0,.6f); L(0,1,.02f,1); break;
    case '?': gw = .56f; A(.28f,.27f,.28f,.27f,-170,75); L(.35f,.53f,.29f,.66f); L(.29f,1,.3f,1); break;
    case '+': gw = .56f; L(0,.55f,.56f,.55f); L(.28f,.27f,.28f,.83f); break;
    case '-': gw = .44f; L(0,.55f,.44f,.55f); break;
    case ':': gw = .02f; L(0,.3f,.02f,.3f); L(0,.86f,.02f,.86f); break;
    case '/': gw = .5f; L(.5f,-.04f,0,1.04f); break;
    case '%': gw = .9f; A(.18f,.2f,.17f,.2f,0,360); A(.72f,.8f,.17f,.2f,0,360); L(.72f,0,.18f,1); break;
    case '\'': gw = 0; L(0,0,0,.2f); break;
    case '*': gw = .44f; L(0,.36f,.44f,.84f); L(.44f,.36f,0,.84f); break;       /* times */
    case '<': gw = .4f; L(.4f,.12f,0,.52f); L(0,.52f,.4f,.92f); break;
    case '>': gw = .4f; L(0,.12f,.4f,.52f); L(.4f,.52f,0,.92f); break;
    }
}
static float letter_d(float x, float y) { float d = 1e9; for (int k = 0; k < gn; k++) d = fminf(d, segd(x, y, G[k].ax, G[k].ay, G[k].bx, G[k].by)); return d; }
/* one glyph, cap height h, stroke t, outline o; (x, y) is the top left of its ink box */
static void draw_letter(char c, float x, float y, float h, float t, float o, col top, col bot, col line_c)
{
    letter(c);
    float m = t / 2 + o, w = gw * h;
    EACH(x, y, x + w + 2 * m, y + h * 1.2f + 2 * m) {
        float lx = (PX - x - m) / h, ly = (PY - y - m) / h, d = letter_d(lx, ly) * h;
        if (d <= m && o > 0) over(&C[j][i], line_c);
        if (d <= t / 2) over(&C[j][i], lerpc(top, bot, fminf(1, fmaxf(0, ly))));
    }
}
