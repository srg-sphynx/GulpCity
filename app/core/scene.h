/* scene.h: draws the city, the holes and everything in them. */

#define WHITE_ 0xffffff
static float atan2_(float y, float x)       /* near enough for drawing */
{
    float a = fabs_(x), b = fabs_(y), q = minf(a, b) / maxf(1e-6f, maxf(a, b)), r = q * (.9724f - .1919f * q * q);
    if (b > a) r = PI / 2 - r; if (x < 0) r = PI - r; return y < 0 ? -r : r;
}
/* ---- hole designs ---- */
enum { P_SOLID, P_TWO, P_INNER, P_RAINBOW, P_SPRINKLE, P_DOTS };        /* how the ring is coloured */
enum { X_NONE, X_EARS, X_TEETH, X_PETALS, X_CROWN, X_SPIKES, X_RAYS };            /* what sticks out of it */
typedef struct { const char *name; uint32_t a, b; uint8_t pattern, extra; int16_t price; } skin_t;
#define N_SKINS 24
static const skin_t SKIN[N_SKINS] = {
    { "BUBBLE", 0xff4fa3, 0xff8fc6, P_SOLID, 0, 0 }, { "SKY", 0x2fa8ff, 0x7fd0ff, P_SOLID, 0, 60 }, { "LIME", 0x58d64a, 0xa8f27a, P_SOLID, 0, 60 }, { "SUNNY", 0xffc41e, 0xffe680, P_SOLID, 0, 60 },
    { "TANGO", 0xff7a2a, 0xffb27a, P_SOLID, 0, 90 }, { "GRAPE", 0x9a5cff, 0xc8a2ff, P_SOLID, 0, 90 }, { "CANDY", 0xff3b4e, 0xffffff, P_TWO, 0, 180 }, { "BEE", 0xffcf26, 0x2a2440, P_TWO, 0, 220 },
    { "MELON", 0x3fbf56, 0xff6b81, P_INNER, 0, 260 }, { "ICE", 0x8fe9ff, 0xffffff, P_TWO, X_TEETH, 320 }, { "KITTY", 0xffa64d, 0xffe0bd, P_SOLID, X_EARS, 400 }, { "SHARK", 0x5b87b8, 0xffffff, P_SOLID, X_TEETH, 500 },
    { "DAISY", 0xffd23c, 0xffffff, P_SOLID, X_PETALS, 600 }, { "DONUT", 0xff8fd0, 0xffffff, P_SPRINKLE, 0, 750 }, { "RAINBOW", 0xffffff, 0xffffff, P_RAINBOW, 0, 1000 }, { "ROYAL", 0xffc93c, 0xb14dff, P_INNER, X_CROWN, 1500 },
    { "MINT", 0x7fe8c8, 0xffffff, P_TWO, 0, 200 }, { "LADYBUG", 0xff3b4e, 0x2a2440, P_DOTS, 0, 280 }, { "CACTUS", 0x4fbf6a, 0xb8f08a, P_INNER, X_SPIKES, 420 }, { "COOKIE", 0xd9a062, 0x6b4226, P_DOTS, 0, 480 },
    { "SUNRISE", 0xff9a3c, 0xffe14d, P_INNER, X_RAYS, 650 }, { "GALAXY", 0x6a4cff, 0xffffff, P_SPRINKLE, X_SPIKES, 850 }, { "FROSTY", 0xcfefff, 0x5fc8ff, P_INNER, X_PETALS, 1100 }, { "COMET", 0x5ff2ff, 0xff4fd8, P_RAINBOW, X_RAYS, 2000 },
};
static uint32_t rainbow(float h)
{
    static const uint32_t C[7] = { 0xff4f58, 0xff9a3c, 0xffe14d, 0x57d65a, 0x3bb4ff, 0x9a5cff, 0xff4f58 };
    int i; h -= (float)(int)h; if (h < 0) h += 1; h *= 6; i = (int)h; if (i > 5) i = 5;
    return mixhex(C[i], C[i + 1], h - (float)i);
}
static int class_of(int m) { return MODEL[m].need > 5 ? 2 : MODEL[m].need > 1.9f; }

/* The ring is drawn in the city or flat on a menu: rp() places a point given in hole radii. */
static struct { int flat; float x, z, r, sx, sy, rx, ry; } rm;
static void rp(gc_vtx *v, float ux, float uz, float up, uint32_t c)
{
    if (rm.flat) *v = (gc_vtx){ (rm.sx + ux * rm.rx) / r_hw - 1, 1 - (rm.sy + uz * rm.ry - up * rm.ry) / r_hh, 0, 1, 248 * r_u, 112 * r_v, c };
    else { to_clip(rm.x + ux * rm.r, up * rm.r + .02f, rm.z + uz * rm.r, v); v->z -= .0035f * v->w; v->u = 248 * r_u; v->v = 112 * r_v; v->rgba = c; }
}
static void rquad(float ax, float az, float bx, float bz, float cx, float cz, float dx, float dz, uint32_t c0, uint32_t c1)
{
    gc_vtx p[4]; rp(&p[0], ax, az, 0, c0); rp(&p[1], bx, bz, 0, c0); rp(&p[2], cx, cz, 0, c1); rp(&p[3], dx, dz, 0, c1); r_poly(p, 4, 0);
}
static void rtri(float ax, float az, float bx, float bz, float cx, float cz, float up, uint32_t c0, uint32_t c1)
{
    gc_vtx p[3]; rp(&p[0], ax, az, 0, c0); rp(&p[1], bx, bz, 0, c0); rp(&p[2], cx, cz, up, c1); r_poly(p, 3, 0);
}
static void ring_shape(int skin, int n, float t, float w)
{
    const skin_t *s = &SKIN[skin]; float in = .985f, out = 1 + w;
    for (int k = 0; k < n; k++) {
        float a = (float)k * 2 * PI / (float)n, b = (float)(k + 1) * 2 * PI / (float)n, ca = cosine(a), sa = sine(a), cb = cosine(b), sb = sine(b);
        uint32_t c = s->a, e;
        if (s->pattern == P_TWO) c = k & 1 ? s->b : s->a;
        if (s->pattern == P_RAINBOW) c = rainbow((float)k / (float)n + t * .25f);
        if (s->pattern == P_DOTS && k % 3 == 1) c = s->b;
        if (s->pattern == P_SPRINKLE && k % 3 == 1) c = rainbow((float)(k * 7 % n) / (float)n);
        e = s->pattern == P_INNER ? s->b : mixhex(c, 0xffffff, .3f);
        if (s->pattern == P_INNER && n > 8) {
            float m = 1 + w * .42f;
            rquad(ca * in, sa * in, cb * in, sb * in, cb * m, sb * m, ca * m, sa * m, hex(e, 1), hex(e, 1));
            rquad(ca * m, sa * m, cb * m, sb * m, cb * out, sb * out, ca * out, sa * out, hex(c, 1), hex(c, 1));
        } else rquad(ca * in, sa * in, cb * in, sb * in, cb * out, sb * out, ca * out, sa * out, hex(e, 1), hex(c, 1));
    }
    if (s->extra == X_EARS) for (int k = 0; k < 2; k++) {
        float a = -PI / 2 + (k ? .62f : -.62f), l = a - .33f, r = a + .33f; int lift = !rm.flat;
        rtri(cosine(l) * out * .99f, sine(l) * out * .99f, cosine(r) * out * .99f, sine(r) * out * .99f, cosine(a) * 1.55f, sine(a) * 1.55f, lift ? .3f : 0, hex(s->a, 1), hex(mixhex(s->a, 0xffffff, .2f), 1));
        rtri(cosine(a - .17f) * (out + .02f), sine(a - .17f) * (out + .02f), cosine(a + .17f) * (out + .02f), sine(a + .17f) * (out + .02f), cosine(a) * 1.42f, sine(a) * 1.42f, lift ? .24f : 0, hex(0xff9fb8, 1), hex(0xff9fb8, 1));
    }
    if (s->extra == X_TEETH) for (int k = 0; k < 10; k++) { float a = ((float)k + .5f) * PI / 5; rtri(cosine(a - .24f), sine(a - .24f), cosine(a + .24f), sine(a + .24f), cosine(a) * .74f, sine(a) * .74f, 0, hex(0xffffff, 1), hex(0xdff4ff, 1)); }
    if (s->extra == X_PETALS) for (int k = 0; k < 12; k++) { float a = (float)k * PI / 6 + t * .4f, q = .2f, m = out + .16f; rquad(cosine(a - .1f) * out, sine(a - .1f) * out, cosine(a + .1f) * out, sine(a + .1f) * out, cosine(a + q) * m, sine(a + q) * m, cosine(a - q) * m, sine(a - q) * m, hex(0xf3f3ff, 1), hex(0xffffff, 1)); rtri(cosine(a - q) * m, sine(a - q) * m, cosine(a + q) * m, sine(a + q) * m, cosine(a) * (m + .16f), sine(a) * (m + .16f), 0, hex(0xffffff, 1), hex(0xffffff, 1)); }
    if (s->extra == X_SPIKES) for (int k = 0; k < 12; k++) { float a = ((float)k + .5f) * PI / 6; rtri(cosine(a - .13f) * out, sine(a - .13f) * out, cosine(a + .13f) * out, sine(a + .13f) * out, cosine(a) * (out + .2f), sine(a) * (out + .2f), rm.flat ? 0 : .06f, hex(s->a, 1), hex(mixhex(s->b, 0xffffff, .5f), 1)); }
    if (s->extra == X_RAYS) for (int k = 0; k < 8; k++) { float a = (float)k * PI / 4 + t * .7f, m = out + (k & 1 ? .22f : .4f); uint32_t c = s->pattern == P_RAINBOW ? rainbow((float)k / 8 + t * .25f) : s->b; rtri(cosine(a - .16f) * out, sine(a - .16f) * out, cosine(a + .16f) * out, sine(a + .16f) * out, cosine(a) * m, sine(a) * m, 0, hex(c, 1), hex(mixhex(c, 0xffffff, .6f), 1)); }
    if (s->extra == X_CROWN) for (int k = 0; k < 9; k++) { float a = (float)k * PI / 4.5f - PI / 2; rtri(cosine(a - .2f) * out, sine(a - .2f) * out, cosine(a + .2f) * out, sine(a + .2f) * out, cosine(a) * (out + .26f), sine(a) * (out + .26f), rm.flat ? 0 : .12f, hex(0xffb020, 1), hex(0xfff0a0, 1)); }
}

/* ---- ground, with the holes cut out of it ---- */
typedef struct { float x, z, u, v; } gp;
static struct { float x, z, r; int n; float px[20], pz[20]; } cut[NHOLES]; static int n_cut;
static float gy_;
static uint32_t gcol;
/* keeps what lies on the side of the line through (ax,az) with normal (nx,nz) where the product is >= 0 */
static int gclip(const gp *p, int n, gp *o, float ax, float az, float nx, float nz)
{
    int m = 0;
    for (int k = 0; k < n; k++) {
        const gp *q = &p[k], *e = &p[k + 1 == n ? 0 : k + 1]; float dq = (q->x - ax) * nx + (q->z - az) * nz, de = (e->x - ax) * nx + (e->z - az) * nz;
        if (dq >= 0) o[m++] = *q;
        if ((dq >= 0) != (de >= 0)) { float t = dq / (dq - de); o[m++] = (gp){ q->x + (e->x - q->x) * t, q->z + (e->z - q->z) * t, q->u + (e->u - q->u) * t, q->v + (e->v - q->v) * t }; }
    }
    return m;
}
static void gemit(const gp *p, int n)
{
    static gc_vtx v[16];
    if (n > 12) n = 12;
    for (int k = 0; k < n; k++) ground_vtx(&v[k], p[k].x, gy_, p[k].z, p[k].u, p[k].v, gcol);
    r_poly(v, n, 0);
}
static void gpoly(const gp *p, int n, int from)
{
    static gp room[NHOLES + 1][2][16];                  /* one pair for each depth: it calls itself once per hole */
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (int k = 0; k < n; k++) { x0 = minf(x0, p[k].x); x1 = maxf(x1, p[k].x); z0 = minf(z0, p[k].z); z1 = maxf(z1, p[k].z); }
    for (int h = from; h < n_cut; h++) {
        float cx = cut[h].x, cz = cut[h].z, r = cut[h].r, dx = clampf(cx, x0, x1) - cx, dz = clampf(cz, z0, z1) - cz; int apart = 0;
        if (dx * dx + dz * dz >= r * r) continue;
        for (int e = 0; e < cut[h].n && !apart; e++) {
            int f = (e + 1) % cut[h].n, all = 1; float nx = cut[h].pz[f] - cut[h].pz[e], nz = cut[h].px[e] - cut[h].px[f];
            for (int k = 0; k < n && all; k++) if ((p[k].x - cut[h].px[e]) * nx + (p[k].z - cut[h].pz[e]) * nz < 0) all = 0;
            apart = all;
        }
        if (apart) continue;
        for (int e = 0; e < cut[h].n; e++) {            /* one wedge of ground beyond each side of the hole */
            int f = (e + 1) % cut[h].n, m; gp *a = room[h][0], *b = room[h][1];
            float ax = cut[h].px[e], az = cut[h].pz[e], bx = cut[h].px[f], bz = cut[h].pz[f];
            m = gclip(p, n, a, ax, az, bz - az, ax - bx); if (m < 3) continue;
            m = gclip(a, m, b, cx, cz, -(az - cz), ax - cx); if (m < 3) continue;
            m = gclip(b, m, a, cx, cz, bz - cz, -(bx - cx)); if (m < 3) continue;
            gpoly(a, m, h + 1);
        }
        return;
    }
    gemit(p, n);
}
/* A rectangle of ground showing texels (u,v,w,h); turned: the texture's length runs along x */
static void gquad(float x, float z, float w, float d, float u, float v, float tw, float th, int turned, int flip)
{
    float in = .7f, u0 = u + in, u1 = u + tw - in, v0 = v + in, v1 = v + th - in; gp p[4];
    if (x > cam.r || x + w < cam.l || z > cam.s || z + d < cam.n) return;
    if (flip) { float t = v0; v0 = v1; v1 = t; }
    if (turned) { p[0] = (gp){ x, z, u0, v0 }; p[1] = (gp){ x, z + d, u1, v0 }; p[2] = (gp){ x + w, z + d, u1, v1 }; p[3] = (gp){ x + w, z, u0, v1 }; }
    else { p[0] = (gp){ x, z, u0, v0 }; p[1] = (gp){ x, z + d, u0, v1 }; p[2] = (gp){ x + w, z + d, u1, v1 }; p[3] = (gp){ x + w, z, u1, v0 }; }
    gpoly(p, 4, 0);
}
static int g_texel(int m) { return m == G_GRASS ? 0 : m == G_PLAZA ? 1 : m == G_LOT ? 2 : 3; }
static void draw_ground(float t)
{
    static const uint8_t CELL[4][2] = { { 128, 0 }, { 192, 0 }, { 64, 64 }, { 128, 64 } };
    int b0 = clampi((int)((cam.l) / BLOCK) - 1, 0, NB), b1 = clampi((int)(cam.r / BLOCK), 0, NB), a0 = clampi((int)(cam.n / BLOCK) - 1, 0, NB), a1 = clampi((int)(cam.s / BLOCK), 0, NB), far = cam.px < 3.3f;
    float dx = sine(t * .8f) * 1.6f, dz = cosine(t * .6f) * 1.6f;
    r_state((far ? TEX_GROUND_S : TEX_GROUND) + g.theme, 0, 1);
    gy_ = 0; gcol = !g.night || g.theme == NEON ? 0xffffffffu : g.theme == SPOOKY ? pack_rgb(.86f, .84f, 1, 1) : pack_rgb(.5f, .5f, .78f, 1);
    for (int z = a0; z <= a1; z++) for (int x = b0; x <= b1; x++) {
        float X = (float)x * BLOCK, Z = (float)z * BLOCK;
        gquad(X, Z, ROAD, ROAD, 64, 0, 64, 64, 0, 0);
        if (z < NB) { if (far) gquad(X, Z + ROAD, ROAD, 32, 0, 0, 64, 128, 0, 0); else { gquad(X, Z + ROAD, ROAD, 16, 0, 0, 64, 128, 0, 0); gquad(X, Z + ROAD + 16, ROAD, 16, 0, 0, 64, 128, 0, 1); } }
        if (x < NB) { if (far) gquad(X + ROAD, Z, 32, ROAD, 0, 0, 64, 128, 1, 0); else { gquad(X + ROAD, Z, 16, ROAD, 0, 0, 64, 128, 1, 0); gquad(X + ROAD + 16, Z, 16, ROAD, 0, 0, 64, 128, 1, 1); } }
        if (x < NB && z < NB) for (int k = 0; k < 4; k++) { const uint8_t *c = CELL[g_texel(mat[z][x][k])]; gquad(X + ROAD + (float)(k & 1) * 16, Z + ROAD + (float)(k >> 1) * 16, 16, 16, c[0], c[1], 64, 64, 0, 0); }
    }
    /* the sea, a little lower, and the quay */
    if (cam.l < 0 || cam.n < 0 || cam.r > MAP || cam.s > MAP) {
        int save = n_cut; float T = MAP / 6;
        n_cut = 0; gy_ = -1.6f;
        for (int z = -4; z < 10; z++) for (int x = -4; x < 10; x++) {
            float X = (float)x * T, Z = (float)z * T;
            if (X >= 0 && X + T <= MAP + .1f && Z >= 0 && Z + T <= MAP + .1f) continue;
            gquad(X, Z, T, T, 194 + dx, 66 + dz, 60, 60, 0, 0);
        }
        n_cut = save;
        for (int k = 0; k < 8; k++) {
            float a = (float)k * MAP / 8, b = a + MAP / 8; gc_vtx p[4]; uint32_t c = hex(0xb9b0a8, 1), e = hex(0x6f6a78, 1);
            if (cam.s > MAP && b > cam.l && a < cam.r) { ground_vtx(&p[0], a, -1.6f, MAP, 194, 60, e); ground_vtx(&p[1], b, -1.6f, MAP, 254, 60, e); ground_vtx(&p[2], b, 0, MAP, 254, 50, c); ground_vtx(&p[3], a, 0, MAP, 194, 50, c); r_poly(p, 4, 1); }
            if (b > cam.n && a < cam.s) {
                if (cam.l < 0) { ground_vtx(&p[0], 0, -1.6f, a, 194, 60, e); ground_vtx(&p[1], 0, -1.6f, b, 254, 60, e); ground_vtx(&p[2], 0, 0, b, 254, 50, c); ground_vtx(&p[3], 0, 0, a, 194, 50, c); r_poly(p, 4, 1); }
                if (cam.r > MAP) { ground_vtx(&p[0], MAP, -1.6f, b, 194, 60, e); ground_vtx(&p[1], MAP, -1.6f, a, 254, 60, e); ground_vtx(&p[2], MAP, 0, a, 254, 50, c); ground_vtx(&p[3], MAP, 0, b, 194, 50, c); r_poly(p, 4, 1); }
            }
        }
    }
}

/* ---- holes ---- */
static float shown_r(const hole_t *h) { return h->alive ? h->r * (1 + .1f * sine(h->grow * PI)) : h->r * maxf(0, h->dying) * .9f; }
static void find_cuts(void)
{
    n_cut = 0;
    for (int i = 0; i < n_ho; i++) {
        const hole_t *h = &ho[i]; float r = shown_r(h), px; int n;
        if (r < .15f || (!h->alive && h->dying <= 0)) continue;
        if (h->x + r * 1.6f < cam.l || h->x - r * 1.6f > cam.r || h->z + r * 1.6f < cam.n || h->z - r * 1.6f > cam.s) continue;
        px = r * cam.px; n = px > 34 ? 18 : px > 14 ? 14 : 10;
        cut[n_cut].x = h->x; cut[n_cut].z = h->z; cut[n_cut].r = r; cut[n_cut].n = n;
        for (int k = 0; k < n; k++) { float a = (float)k * 2 * PI / (float)n; cut[n_cut].px[k] = h->x + cosine(a) * r; cut[n_cut].pz[k] = h->z + sine(a) * r; }
        n_cut++;
    }
}
#define PIT 0x0d0822
/* What is switched on shows round the hole, each in a way of its own; never more than 24 triangles. */
static void aura(int what, uint32_t c, float w)
{
    float t = g.t, o = 1.04f + w; uint32_t a = hex(c, 1), b = hex(mixhex(c, WHITE_, .55f), 1);
    if (what == MAGNET) for (int k = 0; k < 10; k++) { float A = (float)k * PI / 5, q = t * 1.3f + (float)(k & 1) * .5f, m; q -= (float)(int)q; m = o + .95f * (1 - q); rtri(cosine(A - .13f) * (m + .2f), sine(A - .13f) * (m + .2f), cosine(A + .13f) * (m + .2f), sine(A + .13f) * (m + .2f), cosine(A) * m, sine(A) * m, 0, b, a); }          /* arrows, all pointing in */
    if (what == TURBO) for (int k = 0; k < 7; k++) { float A = atan2_(-ho[0].dz, -ho[0].dx) + (float)(k - 3) * .27f, q = t * 2.4f + (float)(k * 5 % 7) / 7, l; q -= (float)(int)q; l = o + .15f + q * .5f; rquad(cosine(A - .11f) * l, sine(A - .11f) * l, cosine(A + .11f) * l, sine(A + .11f) * l, cosine(A + .02f) * (l + .7f), sine(A + .02f) * (l + .7f), cosine(A - .02f) * (l + .7f), sine(A - .02f) * (l + .7f), b, a); }      /* streaks behind it */
    if (what == GIANT) for (int k = 0; k < 12; k++) { float A = (float)k * PI / 6, B = A + PI / 6, q = t * .9f, m; q -= (float)(int)q; m = o + q * .6f; rquad(cosine(A) * m, sine(A) * m, cosine(B) * m, sine(B) * m, cosine(B) * (m + .2f * (1 - q) + .05f), sine(B) * (m + .2f * (1 - q) + .05f), cosine(A) * (m + .2f * (1 - q) + .05f), sine(A) * (m + .2f * (1 - q) + .05f), b, a); }                    /* a ring that swells */
    if (what == FREEZE) for (int k = 0; k < 6; k++) { float A = (float)k * PI / 3 + t * .5f, c0 = cosine(A), s0 = sine(A); rquad((o) * c0 + s0 * .08f, (o) * s0 - c0 * .08f, (o) * c0 - s0 * .08f, (o) * s0 + c0 * .08f, 1.8f * c0 - s0 * .05f, 1.8f * s0 + c0 * .05f, 1.8f * c0 + s0 * .05f, 1.8f * s0 - c0 * .05f, b, a); for (int e = -1; e < 2; e += 2) rtri(1.32f * c0, 1.32f * s0, 1.5f * c0, 1.5f * s0, 1.7f * c0 - s0 * .3f * (float)e, 1.7f * s0 + c0 * .3f * (float)e, 0, a, b); }      /* a snowflake */
    if (what == N_POWERS) for (int k = 0; k < 6; k++) { float A = (float)k * PI / 3 - t * 1.5f; for (int e = 0; e < 2; e++) { float m = o + .02f + (float)e * .34f, n = m + .34f, B = A + (float)e * .5f, C = B + .5f, d = .2f - .1f * (float)e, f = .1f - .09f * (float)e; rquad(cosine(B) * m, sine(B) * m, cosine(B + d) * m, sine(B + d) * m, cosine(C + f) * n, sine(C + f) * n, cosine(C) * n, sine(C) * n, e ? a : b, a); } }      /* arms that wind in */
}
static void draw_holes(void)
{
    for (int i = 0, c = 0; i < n_ho && c < n_cut; i++) {
        const hole_t *h = &ho[i]; const skin_t *s = &SKIN[h->skin]; float r = cut[c].r, d = r * 1.25f + .4f; int n = cut[c].n; uint32_t top;
        if (cut[c].x != h->x || cut[c].z != h->z) continue;
        top = s->pattern == P_RAINBOW ? rainbow(g.t * .25f) : s->a;
        for (int k = 0; k < n; k++) {       /* the far wall, lit by the rim and lost in the dark */
            int e = (k + 1) % n; gc_vtx p[4]; float sh = .62f + .16f * cosine(((float)k + .5f) * 2 * PI / (float)n); uint32_t ct = hex(mixhex(PIT, top, sh), 1), cb = hex(PIT, 1);
            if (cut[c].pz[k] + cut[c].pz[e] > 2 * h->z + r) continue;
            ground_vtx(&p[0], cut[c].px[k], -d, cut[c].pz[k], 248, 112, cb); ground_vtx(&p[1], cut[c].px[e], -d, cut[c].pz[e], 248, 112, cb);
            ground_vtx(&p[2], cut[c].px[e], 0, cut[c].pz[e], 248, 112, ct); ground_vtx(&p[3], cut[c].px[k], 0, cut[c].pz[k], 248, 112, ct);
            r_poly(p, 4, 1);
        }
        rm.flat = 0; rm.x = h->x; rm.z = h->z; rm.r = r;
        ring_shape(h->skin, n, g.t, clampf(.17f - r * .006f, .08f, .16f) + (h->boost > 0 && ((int)(g.t * 10) & 1) ? .05f : 0));
        if (h->power >= 0 && h->alive) aura(h->power, POWER_C[h->power], .16f);
        else if (!i && g.playing && (g.mode == HOLE || g.mode == FLOATY || g.end > 0)) aura(N_POWERS, g.mode == FLOATY ? 0x8fe0ff : 0x8a5cff, .16f);
        c++;
    }
}

/* ---- things ---- */
static void turn_of(const obj_t *o, float r[9])
{
    float c = cosine(o->yaw), s = sine(o->yaw), y[9] = { c, 0, s, 0, 1, 0, -s, 0, c };
    if (o->tilt == 0) { for (int k = 0; k < 9; k++) r[k] = y[k]; return; }
    {   /* lean towards (lx, lz): turn about the level axis at right angles to it */
        float ax = o->lz, az = -o->lx, ct = cosine(o->tilt), st = sine(o->tilt), k = 1 - ct;
        float m[9] = { ct + ax * ax * k, -az * st, ax * az * k, az * st, ct, -ax * st, ax * az * k, ax * st, ct + az * az * k };
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i * 3 + j] = m[i * 3] * y[j] + m[i * 3 + 1] * y[3 + j] + m[i * 3 + 2] * y[6 + j];
    }
}
static int16_t vis_next[MAXOBJ], vis_head[24]; static int n_ghost; static int16_t ghosts[12];
static void draw_thing(int i, float alpha)
{
    obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model]; float r[9], p[3] = { o->x, o->y, o->z }, big = 1, glow = 0;
    turn_of(o, r);
    if (o->model == M_COIN && o->state == STILL) { float a = g.t * 3 + o->x * .3f + o->z * .3f, c = cosine(a), s = sine(a), ct = .6f, st = -.8f; r[0] = c; r[1] = s * st; r[2] = s * ct; r[3] = 0; r[4] = ct; r[5] = -st; r[6] = -s; r[7] = c * st; r[8] = c * ct; big = maxf(1.15f, cam.dist * .019f); glow = .3f; }          /* leaning back, so that its face is seen from above */
    if (minds(o->model, ho[0].r)) glow = .12f + .16f * sine(g.t * 9);        /* a bomb that would hurt winks */
    r_swing = (float)o->swing * (1 / 160.f);
    if (o->free) { float hc = mid_of(o->model); p[0] -= r[1] * hc; p[1] += hc - r[4] * hc; p[2] -= r[7] * hc; }      /* about its middle */
    else if (o->tilt > 0) { float f = o->edge, k = f * (1 - cosine(o->tilt)); p[0] += o->lx * k; p[2] += o->lz * k; p[1] += f * sine(o->tilt); }     /* about the edge of its base */
    r_model(o->model, p, r, big, o->paint, o->state == FALL ? ho[o->hole].r * 1.7f + m->h * .35f : 0, alpha, glow);
    r_swing = 0;
}
static void shadow_poly(const obj_t *o, float a)
{
    const model_t *m = &MODEL[o->model]; int side = fabs_(sine(o->yaw)) > .7f; float hx = side ? m->hz : m->hx, hz = side ? m->hx : m->hz, sx = minf(m->h * .3f, 9), sz = -minf(m->h * .12f, 4);
    float p[6][2] = { { -hx, hz }, { hx, hz }, { hx + sx, hz + sz }, { hx + sx, -hz + sz }, { -hx + sx, -hz + sz }, { -hx, -hz } }; gc_vtx v[6]; uint32_t c = pack_rgb(.05f, .03f, .2f, a);
    for (int k = 0; k < 6; k++) { ground_vtx(&v[k], o->x + p[k][0], .02f, o->z + p[k][1], ART[A_SOLID].x + 4, ART[A_SOLID].y + 4, c); v[k].z -= .002f * v[k].w; }
    r_poly(v, 6, 0);
}
static void blob(float x, float y, float z, float rx, float rz, int cell, uint32_t c, float bias)
{
    const art_t *a = &ART[cell]; gc_vtx v[4];
    for (int k = 0; k < 4; k++) { int r = k == 1 || k == 2, f = k > 1; ground_vtx(&v[k], x + (r ? rx : -rx), y, z + (f ? -rz : rz), a->x + (r ? a->w : 0), a->y + (f ? 0 : a->h), c); v[k].z -= bias * v[k].w; }
    r_poly(v, 4, 0);
}
/* keep: triangles to leave for the interface. focus: the hole nothing may hide, or -1. */
static void draw_city(int keep, int focus)
{
    int limit = r_limit, c0 = clampi((int)((cam.l - 12) * .125f), 0, CELLS - 1), c1 = clampi((int)((cam.r + 12) * .125f), 0, CELLS - 1), d0 = clampi((int)((cam.n - 12) * .125f), 0, CELLS - 1), d1 = clampi((int)((cam.s + 20) * .125f), 0, CELLS - 1);
    int small = cam.px < 4.2f, n_shadow = 0; static int16_t shadow[600]; float tilt = cam.cp / cam.sp;
    sun = g.theme == CANYON ? (light_t){ { -.42f, .66f, .62f }, .58f, .54f, { 1.08f, .99f, .88f } } : g.night && g.theme != NEON ? (light_t){ { -.46f, .68f, .57f }, .56f, .42f, { .84f, .84f, 1.12f } } : g.theme == SWEETS ? (light_t){ { -.42f, .72f, .55f }, .68f, .42f, { 1.05f, 1.f, 1.f } } : g.theme == NEON ? (light_t){ { -.42f, .72f, .55f }, .62f, .42f, { .92f, .9f, 1.12f } } : g.theme == SNOW ? (light_t){ { -.42f, .72f, .55f }, .66f, .42f, { .97f, 1.f, 1.06f } } : (light_t){ { -.42f, .72f, .55f }, .62f, .46f, { 1.03f, 1.f, .95f } };
    r_limit = maxi(200, limit - keep);
    find_cuts(); draw_ground(g.t);
    r_state((small ? TEX_WORLD_S : TEX_WORLD) + (g.night != 0), 0, 1);
    draw_holes();
    for (int k = 0; k < N_PICKUPS && g.powers; k++) if (pu[k].wait <= 0) {
        float y = g.t * 2.2f + (float)k, c = cosine(y), s = sine(y), R[9] = { c, 0, s, 0, 1, 0, -s, 0, c }, P[3] = { pu[k].x, .55f + .2f * sine(g.t * 3 + (float)k), pu[k].z }, big = maxf(1, cam.dist * .02f);
        if (P[0] > cam.l - 2 && P[0] < cam.r + 2 && P[2] > cam.n - 2 && P[2] < cam.s + 3) r_model(M_POWER, P, R, big, POWER_C[pu[k].kind], 0, 1, .16f);
    }
    for (int k = 0; k < 24; k++) vis_head[k] = -1;
    n_ghost = 0;
    for (int cz = d0; cz <= d1; cz++) for (int cx = c0; cx <= c1; cx++) for (int i = head[cz * CELLS + cx]; i >= 0; i = ob[i].next) {
        obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model]; float f = maxf(m->hx, m->hz), px = (foot(o->model) * 2 + m->h * .5f) * cam.px; int b;
        if (o->x + f < cam.l || o->x - f > cam.r || o->z + f < cam.n || o->z - f - m->h * tilt > cam.s) continue;
        if (o->model == M_COIN || o->model == M_CHEST || o->model == M_BOMB) px = maxf(px, 26); else if (px < (r_limit > 3000 ? 3.f : 6.5f) && o->state != FALL) continue;
        if (focus >= 0 && m->h > 3.4f && o->state != FALL) {    /* would it stand in front of the player? */
            const hole_t *h = &ho[focus]; int hides = (fabs_(o->x - h->x) < m->hx && fabs_(o->z - h->z) < m->hz) || (o->z > h->z + h->r * .2f && o->z - m->hz - h->z - h->r * .3f < m->h * tilt * .95f && fabs_(o->x - h->x) < m->hx + h->r * .8f);
            o->ghost = clampf(o->ghost + (hides ? .12f : -.12f), 0, 1);
            if (o->ghost > 0 && (m->need > 3 || (m->hx > h->r * .7f && m->h > 1.5f)) && n_ghost < 12) { ghosts[n_ghost++] = (int16_t)i; continue; }
        }
        b = o->state == FALL ? 23 : clampi((int)(px * .22f), 0, 22);
        vis_next[i] = vis_head[b]; vis_head[b] = (int16_t)i;
    }
    r_limit -= n_ghost * 14 + 50;
    for (int b = 23; b >= 0; b--) for (int i = vis_head[b]; i >= 0; i = vis_next[i]) {
        if (r_tris + MODEL[ob[i].model].nt * 5 / 8 + 2 > r_limit) { b = -1; break; }       /* whole things only: half of one would flicker */
        draw_thing(i, 1);
        if (ob[i].state != FALL && n_shadow < (r_limit > 3000 ? 600 : 160)) shadow[n_shadow++] = (int16_t)i;
    }
    r_limit = limit - keep;
    r_state(TEX_ART, 1, 1);
    for (int k = 0; k < n_ghost; k++) if (ob[ghosts[k]].state != FALL) shadow_poly(&ob[ghosts[k]], .22f);
    for (int k = 0; k < n_shadow; k++) {
        const obj_t *o = &ob[shadow[k]]; const model_t *m = &MODEL[o->model]; float f = foot(o->model);
        if (r_tris + 4 > r_limit - n_ghost * 14) break;
        if (m->need > 5 && o->model != M_WHEEL && o->model != M_STADIUM && o->model != M_XMAS && o->model != M_VOLCANO && o->model != M_KRAKEN) { if (o->tilt < .2f && !o->free) shadow_poly(o, .24f); }
        else if (o->free) { float lie = foot_of(o) * 1.3f, up = maxf(0, o->y); blob(o->x, .02f, o->z, lie * (1 + up * .1f), lie * .9f * (1 + up * .1f), A_GLOW, pack_rgb(.05f, .03f, .2f, .4f / (1 + up)), .002f); }
        else if (o->tilt < .5f) blob(o->x + minf(m->h * .1f, .8f), .02f, o->z - .1f, (fabs_(sine(o->yaw)) > .7f ? m->hz : m->hx) * 1.25f + f * .35f, (fabs_(sine(o->yaw)) > .7f ? m->hx : m->hz) * 1.15f + f * .3f, A_GLOW, pack_rgb(.05f, .03f, .2f, .42f), .002f);
    }
    for (int k = 0; k < 48; k++) if (bits[k].life > 0) { const bit_t *b = &bits[k]; float q = 1 - b->t / b->life; blob(b->x, b->y, b->z, b->size * (.5f + q * .5f), b->size * (.5f + q * .5f) / cam.sp, A_DISC, hex(b->c, minf(1, q * 2)), .004f); }
    if (n_ghost) { r_state((small ? TEX_WORLD_S : TEX_WORLD) + (g.night != 0), 1, 1); for (int k = 0; k < n_ghost; k++) draw_thing(ghosts[k], 1 - .7f * ob[ghosts[k]].ghost); }
    r_limit = limit;
}
