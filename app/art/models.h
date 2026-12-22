/* models.h: every object in the city, built from a few solids. Units are metres, y is up,
 * the front of a model faces +z (towards the camera). Faces are wound counter-clockwise
 * seen from outside. Colours are multiplied with the texture; TINT ones also with the
 * colour chosen for each copy. */
typedef struct { float x, y, z, nx, ny, nz, u, v; col c; int tint; } mv;
static mv MV[4096]; static int nmv; static unsigned char MI[4096][3]; static int nmi;
static int tint_on;
typedef struct { float x, y, w, h; } tr;
static const tr T_GLASS = { 0, 0, 64, 64 }, T_FLAT = { 64, 0, 64, 64 }, T_ARCH = { 128, 0, 64, 64 }, T_RIB = { 192, 0, 64, 64 }, T_SHOP = { 0, 64, 64, 32 },
    T_HOUSE = { 0, 96, 64, 32 }, T_BUS = { 64, 64, 64, 32 }, T_AD = { 64, 96, 64, 32 }, T_ROOF = { 128, 64, 32, 32 }, T_CRATE = { 160, 64, 32, 32 }, T_TILE = { 128, 96, 32, 32 },
    T_STRIPE = { 160, 96, 32, 32 }, T_NEON = { 192, 64, 32, 32 }, T_STARS = { 224, 64, 32, 32 }, T_LEAF = { 192, 96, 32, 32 }, T_CARGL = { 224, 96, 16, 32 }, T_W = { 244, 104, 8, 16 };

/* One face; the four corners run counter-clockwise from the texture's bottom left.
 * lo and hi darken towards the ground, which grounds everything without real shadows. */
static void quad(const float p[4][3], tr t, col c, float lo, float hi)
{
    float ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2], bx = p[3][0] - p[0][0], by = p[3][1] - p[0][1], bz = p[3][2] - p[0][2];
    if (fabsf(ax) + fabsf(ay) + fabsf(az) < 1e-5f) { ax = p[2][0] - p[0][0]; ay = p[2][1] - p[0][1]; az = p[2][2] - p[0][2]; }
    if (fabsf(bx) + fabsf(by) + fabsf(bz) < 1e-5f) { bx = p[2][0] - p[0][0]; by = p[2][1] - p[0][1]; bz = p[2][2] - p[0][2]; }
    float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx, l = sqrtf(nx * nx + ny * ny + nz * nz);
    float in = .55f, u0 = t.x + in, u1 = t.x + t.w - in, v0 = t.y + in, v1 = t.y + t.h - in;
    const float uv[4][2] = { { u0, v1 }, { u1, v1 }, { u1, v0 }, { u0, v0 } };
    int tri = fabsf(p[2][0] - p[3][0]) + fabsf(p[2][1] - p[3][1]) + fabsf(p[2][2] - p[3][2]) < 1e-4f;
    for (int k = 0; k < (tri ? 3 : 4); k++)
        MV[nmv + k] = (mv){ p[k][0], p[k][1], p[k][2], nx / l, ny / l, nz / l, tri && k == 2 ? (u0 + u1) / 2 : uv[k][0], uv[k][1], mulc(c, k < 2 ? lo : hi), tint_on };
    MI[nmi][0] = (unsigned char)nmv; MI[nmi][1] = (unsigned char)(nmv + 1); MI[nmi++][2] = (unsigned char)(nmv + 2);
    if (!tri) { MI[nmi][0] = (unsigned char)nmv; MI[nmi][1] = (unsigned char)(nmv + 2); MI[nmi++][2] = (unsigned char)(nmv + 3); }
    nmv += tri ? 3 : 4;
}
/* A box whose top may be smaller: side and top textures, faces to leave out (F B L R T). */
enum { NF = 1, NB = 2, NL = 4, NR = 8, NT = 16 };
static void tbox(float x, float y, float z, float w, float h, float d, float tw, float td, tr side, tr top, col c, col ct, int skip)
{
    float a = w / 2, b = d / 2, e = tw / 2, f = td / 2, t = y + h, lo = y < .3f ? .8f : .94f;
    if (!(skip & NF)) quad((const float[4][3]){ { x - a, y, z + b }, { x + a, y, z + b }, { x + e, t, z + f }, { x - e, t, z + f } }, side, c, lo, 1);
    if (!(skip & NB)) quad((const float[4][3]){ { x + a, y, z - b }, { x - a, y, z - b }, { x - e, t, z - f }, { x + e, t, z - f } }, side, c, lo, 1);
    if (!(skip & NR)) quad((const float[4][3]){ { x + a, y, z + b }, { x + a, y, z - b }, { x + e, t, z - f }, { x + e, t, z + f } }, side, c, lo, 1);
    if (!(skip & NL)) quad((const float[4][3]){ { x - a, y, z - b }, { x - a, y, z + b }, { x - e, t, z + f }, { x - e, t, z - f } }, side, c, lo, 1);
    if (!(skip & NT)) quad((const float[4][3]){ { x - e, t, z + f }, { x + e, t, z + f }, { x + e, t, z - f }, { x - e, t, z - f } }, top, ct, 1, 1);
}
static void box(float x, float y, float z, float w, float h, float d, col c) { tbox(x, y, z, w, h, d, w, d, T_W, T_W, c, c, 0); }
/* n-sided column or cone, optionally with a flat lid */
static void prism(int n, float x, float y, float z, float r0, float r1, float h, tr t, col c, col lid)
{
    float lo = y < .3f ? .8f : .92f;
    for (int k = 0; k < n; k++) {
        float a = (k + .5f) * 2 * (float)M_PI / n, b = (k + 1.5f) * 2 * (float)M_PI / n, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
        quad((const float[4][3]){ { x + cb * r0, y, z + sb * r0 }, { x + ca * r0, y, z + sa * r0 }, { x + ca * r1, y + h, z + sa * r1 }, { x + cb * r1, y + h, z + sb * r1 } }, t, c, lo, 1);
    }
    if (r1 > .01f && lid.a > 0) for (int k = 1; k + 1 < n; k++) {
        float p[4][3]; for (int q = 0; q < 3; q++) { int m = q == 0 ? 0 : q == 1 ? k + 1 : k; float a = (m + .5f) * 2 * (float)M_PI / n; p[q][0] = x + cosf(a) * r1; p[q][1] = y + h; p[q][2] = z + sinf(a) * r1; }
        memcpy(p[3], p[2], 12); quad((const float (*)[3])p, T_W, lid, 1, 1);
    }
}
/* A faceted ball, squashed to ry: a ring of lower faces, a ring of upper faces and a cap. */
static void ball(int n, float x, float y, float z, float r, float ry, tr t, col c, col top)
{
    prism(n, x, y - ry * .55f, z, r * .72f, r, ry * .6f, t, mulc(c, .84f), (col){ 0 });
    prism(n, x, y + ry * .05f, z, r, r * .55f, ry * .7f, t, c, (col){ 0 });
    prism(n, x, y + ry * .75f, z, r * .55f, 0, ry * .25f, t, top, (col){ 0 });
}
static void gable(float x, float y, float z, float w, float d, float h, tr t, col c, col end)
{
    float a = w / 2, b = d / 2, o = .5f;                /* ridge runs left to right */
    quad((const float[4][3]){ { x - a - o, y, z + b + o }, { x + a + o, y, z + b + o }, { x + a + o, y + h, z }, { x - a - o, y + h, z } }, t, c, .88f, 1.04f);
    quad((const float[4][3]){ { x + a + o, y, z - b - o }, { x - a - o, y, z - b - o }, { x - a - o, y + h, z }, { x + a + o, y + h, z } }, t, c, .88f, 1.04f);
    for (int k = 0; k < 2; k++) { float q = k ? x - a : x + a, s = k ? -1 : 1, p[4][3] = { { q, y, z + b * s }, { q, y, z - b * s }, { q, y + h * .92f, z }, { q, y + h * .92f, z } }; quad((const float (*)[3])p, T_W, end, .95f, 1); }
}
static void tinted(int on) { tint_on = on; }
#define WH rgb(0xffffff)

static void m_person(void) { tinted(1); tbox(0, .45f, 0, .62f, .75f, .42f, .5f, .34f, T_W, T_W, WH, WH, 0); tinted(0); tbox(0, 0, 0, .46f, .5f, .32f, .5f, .34f, T_W, T_W, rgb(0x3a4468), rgb(0x3a4468), NT); tbox(0, 1.2f, 0, .46f, .46f, .44f, .4f, .38f, T_W, T_W, rgb(0xf7c79c), rgb(0x6b4226), 0); }
static void m_cone(void) { box(0, 0, 0, .62f, .09f, .62f, rgb(0xff7a2e)); prism(5, 0, .08f, 0, .25f, .05f, .8f, T_STRIPE, rgb(0xffb27a), rgb(0xff7a2e)); }
static void m_hydrant(void) { prism(6, 0, 0, 0, .24f, .2f, .62f, T_W, rgb(0xff4a50), rgb(0xff4a50)); box(0, .34f, 0, .68f, .2f, .2f, rgb(0xffd34e)); prism(6, 0, .62f, 0, .26f, .05f, .2f, T_W, rgb(0xff6a66), WH); }
static void m_bin(void) { prism(6, 0, 0, 0, .34f, .42f, .9f, T_W, rgb(0x3fae7a), rgb(0x2a7d58)); prism(6, 0, .9f, 0, .47f, .4f, .13f, T_W, rgb(0x57cf95), rgb(0x57cf95)); }
static void m_mail(void) { box(0, 0, 0, .14f, .8f, .14f, rgb(0x8a6a4c)); tbox(0, .78f, 0, .46f, .44f, .78f, .3f, .78f, T_W, T_W, rgb(0x4f8df5), rgb(0x79acff), 0); }
static void m_bench(void) { for (int k = 0; k < 2; k++) box(k ? .75f : -.75f, 0, 0, .12f, .42f, .5f, rgb(0x5a6280)); tbox(0, .42f, .08f, 2.f, .1f, .56f, 2, .56f, T_W, T_W, rgb(0xb9793f), rgb(0xe0a05c), NB); tbox(0, .55f, -.24f, 2.f, .5f, .1f, 2, .1f, T_W, T_W, rgb(0xd9954f), rgb(0xf0b56e), 0); }
static void m_lamp(void) { prism(5, 0, 0, 0, .2f, .09f, 4.3f, T_W, rgb(0x55607f), (col){ 0 }); box(0, 4.2f, .5f, .14f, .13f, 1.2f, rgb(0x55607f)); tbox(0, 4.0f, 1.f, .5f, .24f, .8f, .4f, .6f, T_W, T_W, rgb(0xfff2a8), rgb(0x6b7698), 0); }
static void m_light(void) { box(0, 0, 0, .17f, 2.6f, .17f, rgb(0x4c5674)); box(0, 2.4f, 0, .5f, 1.35f, .42f, rgb(0x39415c)); for (int k = 0; k < 3; k++) quad((const float[4][3]){ { -.15f, 2.5f + k * .4f, .23f }, { .15f, 2.5f + k * .4f, .23f }, { .15f, 2.8f + k * .4f, .23f }, { -.15f, 2.8f + k * .4f, .23f } }, T_W, rgb(k == 2 ? 0xff4f58 : k ? 0xffc93c : 0x4fe07a), 1, 1); }
static void m_bush(void) { ball(6, 0, .45f, 0, .85f, .8f, T_LEAF, rgb(0x66c24e), rgb(0x9be26a)); }
static void m_flowers(void) { tbox(0, 0, 0, 1.3f, .5f, .7f, 1.5f, .9f, T_W, T_W, rgb(0xd98a5b), rgb(0x5da83f), 0); static const unsigned c[3] = { 0xff6fa8, 0xffe14d, 0xb98cff }; for (int k = 0; k < 3; k++) tbox(-.44f + k * .44f, .48f, k & 1 ? .1f : -.1f, .3f, .3f, .3f, .4f, .4f, T_W, T_W, rgb(c[k]), mulc(rgb(c[k]), 1.1f), 0); }
static void m_tree(void) { prism(5, 0, 0, 0, .26f, .2f, 1.5f, T_W, rgb(0x9a6a43), (col){ 0 }); tinted(1); ball(7, 0, 2.7f, 0, 1.6f, 1.75f, T_LEAF, rgb(0xe8ece8), rgb(0xffffff)); }
static void m_pine(void) { prism(5, 0, 0, 0, .26f, .22f, .8f, T_W, rgb(0x8a5d3c), (col){ 0 }); tinted(1); for (int k = 0; k < 3; k++) prism(6, 0, .75f + k * 1.15f, 0, 1.5f - k * .36f, .32f - k * .15f, 1.5f, T_LEAF, mulc(rgb(0xffffff), .86f + k * .07f), (col){ 0 }); }
static void m_palm(void) { prism(5, 0, 0, 0, .27f, .17f, 3.8f, T_STRIPE, rgb(0xd9a86c), (col){ 0 }); for (int k = 0; k < 6; k++) { float a = k * (float)M_PI / 3 + .3f, c = cosf(a), s = sinf(a), w = .5f; col g = rgb(k & 1 ? 0x4fbf56 : 0x6bd763);
        quad((const float[4][3]){ { -s * w + c * .9f, 4.05f, c * w + s * .9f }, { s * w + c * .9f, 4.05f, -c * w + s * .9f }, { 0, 3.8f, 0 }, { 0, 3.8f, 0 } }, T_W, g, 1, .85f);
        quad((const float[4][3]){ { c * 2.2f, 3.2f, s * 2.2f }, { s * w + c * .9f, 4.05f, -c * w + s * .9f }, { -s * w + c * .9f, 4.05f, c * w + s * .9f }, { -s * w + c * .9f, 4.05f, c * w + s * .9f } }, T_W, g, 1, 1); }
    ball(5, .1f, 3.65f, .2f, .3f, .3f, T_W, rgb(0x8a5d3c), rgb(0xa5744c)); }
static void m_sign(void) { box(0, 0, 0, .12f, 1.9f, .12f, rgb(0xb9c0d4)); tbox(0, 1.7f, 0, .9f, .9f, .1f, .9f, .1f, T_STARS, T_W, WH, WH, 0); }
static void m_crate(void) { tbox(0, 0, 0, 1.15f, 1.05f, 1.15f, 1.15f, 1.15f, T_CRATE, T_CRATE, rgb(0xd9a062), rgb(0xf3c184), 0); }
static void m_barrel(void) { prism(7, 0, 0, 0, .42f, .42f, 1.05f, T_STRIPE, rgb(0xffa14d), rgb(0xd9702a)); }
static void m_table(void) { prism(6, 0, .62f, 0, .62f, .62f, .1f, T_W, rgb(0xffffff), rgb(0xffffff)); prism(4, 0, 0, 0, .07f, .07f, 2.2f, T_W, rgb(0xe9e9f2), (col){ 0 }); tinted(1); prism(8, 0, 1.95f, 0, 1.45f, .05f, .62f, T_STRIPE, WH, (col){ 0 }); }
static void m_snowman(void) { ball(5, 0, .5f, 0, .68f, .62f, T_W, rgb(0xf3f8ff), WH); ball(5, 0, 1.36f, 0, .48f, .46f, T_W, rgb(0xf3f8ff), WH); prism(5, 0, 1.75f, 0, .36f, .36f, .07f, T_W, rgb(0x343a5a), rgb(0x343a5a)); prism(5, 0, 1.8f, 0, .24f, .24f, .36f, T_W, rgb(0x343a5a), rgb(0x454d74)); tbox(0, 1.36f, .5f, .16f, .14f, .4f, .06f, .3f, T_W, T_W, rgb(0xff8a2b), rgb(0xff8a2b), 0); }
static void m_gift(void) { tinted(1); tbox(0, 0, 0, .95f, .85f, .95f, .95f, .95f, T_W, T_W, WH, WH, 0); tinted(0); tbox(0, .0f, 0, .24f, .88f, .99f, .24f, .99f, T_W, T_W, rgb(0xffe14d), rgb(0xffe98a), NL | NR); tbox(0, 0, 0, .99f, .87f, .24f, .99f, .24f, T_W, T_W, rgb(0xffe14d), rgb(0xffe98a), NF | NB); }
static void wheels(float w, float l, float r) { for (int k = 0; k < 4; k++) { float z = k & 1 ? l : -l, x = k & 2 ? w : -w; tbox(x, 0, z, .3f, r * 2, r * 2, .3f, r * 1.3f, T_W, T_W, rgb(0x262b40), rgb(0x262b40), NT | NF | NB | (k & 2 ? NL : NR)); } }
static void m_car(void)
{
    tinted(1); tbox(0, .32f, 0, 1.86f, .62f, 4.2f, 1.74f, 4.f, T_W, T_W, WH, WH, 0);
    tinted(0); tbox(0, .94f, -.2f, 1.7f, .58f, 2.5f, 1.36f, 1.7f, T_CARGL, T_W, WH, WH, NT);
    tinted(1); tbox(0, 1.52f, -.2f, 1.36f, .04f, 1.7f, 1.32f, 1.66f, T_W, T_W, WH, WH, NF | NB | NL | NR); tinted(0);
    for (int k = 0; k < 2; k++) quad((const float[4][3]){ { k ? .35f : -.8f, .52f, 2.13f }, { k ? .8f : -.35f, .52f, 2.13f }, { k ? .8f : -.35f, .8f, 2.1f }, { k ? .35f : -.8f, .8f, 2.1f } }, T_W, rgb(0xfff4b8), 1, 1);
    wheels(.86f, 1.3f, .36f);
}
static void m_van(void) { tinted(1); tbox(0, .36f, -.35f, 2.f, 1.75f, 3.9f, 1.86f, 3.8f, T_W, T_W, WH, WH, 0); tinted(0); tbox(0, .36f, 2.f, 1.96f, .8f, .95f, 1.9f, .7f, T_W, T_W, rgb(0xeef0f7), rgb(0xffffff), NB); quad((const float[4][3]){ { -.86f, 1.2f, 1.9f }, { .86f, 1.2f, 1.9f }, { .78f, 1.95f, 1.62f }, { -.78f, 1.95f, 1.62f } }, T_CARGL, WH, 1, 1); wheels(.92f, 1.3f, .4f); }
static void m_bus(void) { tinted(1); tbox(0, .4f, 0, 2.5f, 2.6f, 9.4f, 2.4f, 9.3f, T_BUS, T_W, WH, WH, NF | NB); for (int k = 0; k < 2; k++) { float s = k ? -1 : 1; quad((const float[4][3]){ { -1.25f * s, .4f, 4.7f * s }, { 1.25f * s, .4f, 4.7f * s }, { 1.2f * s, 1.5f, 4.68f * s }, { -1.2f * s, 1.5f, 4.68f * s } }, T_W, WH, .85f, 1); tinted(0); quad((const float[4][3]){ { -1.2f * s, 1.5f, 4.68f * s }, { 1.2f * s, 1.5f, 4.68f * s }, { 1.2f * s, 3.f, 4.65f * s }, { -1.2f * s, 3.f, 4.65f * s } }, T_CARGL, WH, 1, 1); tinted(1); } tinted(0); tbox(0, 3, -1, 1.5f, .3f, 2.6f, 1.3f, 2.3f, T_W, T_W, rgb(0xdfe3ee), rgb(0xf5f7fc), 0); wheels(1.16f, 3, .5f); }
static void m_truck(void) { tbox(0, .5f, -.95f, 2.5f, 2.9f, 5.8f, 2.5f, 5.8f, T_STARS, T_W, WH, rgb(0xf2f4fa), 0); tinted(1); tbox(0, .45f, 3.05f, 2.3f, 1.1f, 1.9f, 2.3f, 1.8f, T_W, T_W, WH, WH, NB); tbox(0, 1.55f, 2.85f, 2.3f, .95f, 1.4f, 2.1f, 1.f, T_CARGL, T_W, WH, WH, NB); tinted(0); wheels(1.12f, 2.6f, .5f); }
static void m_boat(void) { tinted(1); tbox(0, 0, -.4f, 1.3f, .8f, 3.6f, 2.f, 4.f, T_W, T_W, WH, rgb(0xf3d9b0), 0); quad((const float[4][3]){ { .65f, 0, 1.4f }, { 1.f, .8f, 1.6f }, { 0, .95f, 3.1f }, { 0, .95f, 3.1f } }, T_W, WH, .85f, 1); quad((const float[4][3]){ { -.65f, 0, 1.4f }, { .65f, 0, 1.4f }, { 0, .95f, 3.1f }, { 0, .95f, 3.1f } }, T_W, WH, .85f, 1); quad((const float[4][3]){ { -1.f, .8f, 1.6f }, { -.65f, 0, 1.4f }, { 0, .95f, 3.1f }, { 0, .95f, 3.1f } }, T_W, WH, .85f, 1); quad((const float[4][3]){ { -1.f, .8f, 1.6f }, { 1.f, .8f, 1.6f }, { 0, .95f, 3.1f }, { 0, .95f, 3.1f } }, T_W, rgb(0xf3d9b0), 1, 1); tinted(0); tbox(0, .8f, -.9f, 1.3f, .7f, 1.5f, 1.1f, 1.2f, T_CARGL, T_W, WH, WH, 0); }
static void m_hedge(void) { tbox(0, 0, 0, 4.4f, 1.05f, .95f, 4.2f, .75f, T_LEAF, T_LEAF, rgb(0x57b04a), rgb(0x86d862), 0); }
static void m_fence(void) { for (int k = 0; k < 5; k++) tbox(-1.8f + k * .9f, 0, 0, .3f, 1.f, .1f, .2f, .1f, T_W, T_W, rgb(0xf5f0e6), WH, NB | NL); box(0, .45f, -.04f, 4.2f, .16f, .06f, rgb(0xded6c6)); }
static void m_kiosk(void) { tinted(1); tbox(0, 0, 0, 2.6f, 1.f, 2.f, 2.6f, 2.f, T_W, T_W, WH, rgb(0xf5e6c8), 0); tinted(0); tbox(0, 1.f, -.2f, 2.3f, 1.1f, 1.5f, 2.3f, 1.5f, T_W, T_W, rgb(0x54607f), rgb(0x54607f), NT); tbox(0, 2.05f, .1f, 3.2f, .5f, 2.8f, 2.6f, 1.8f, T_STRIPE, T_STRIPE, WH, WH, 0); prism(5, 0, 2.55f, 0, .3f, .05f, .7f, T_W, rgb(0xf7c98b), (col){ 0 }); ball(6, 0, 3.4f, 0, .42f, .4f, T_W, rgb(0xff8fbd), rgb(0xffb8d6)); }
static void m_fountain(void) { prism(10, 0, 0, 0, 2.9f, 2.9f, .7f, T_W, rgb(0xd9dde9), rgb(0x59c4f0)); prism(6, 0, .7f, 0, .42f, .32f, 1.3f, T_W, rgb(0xe9edf6), (col){ 0 }); prism(8, 0, 1.8f, 0, .5f, 1.35f, .4f, T_W, rgb(0xd9dde9), rgb(0x7fdcff)); prism(5, 0, 2.2f, 0, .35f, .08f, 1.f, T_W, rgb(0xc5f0ff), rgb(0xffffff)); }
static void m_statue(void) { tbox(0, 0, 0, 2.4f, .5f, 2.4f, 2.2f, 2.2f, T_W, T_W, rgb(0xc9cedd), rgb(0xe3e7f2), 0); tbox(0, .5f, 0, 1.4f, 1.5f, 1.4f, 1.2f, 1.2f, T_W, T_W, rgb(0xb7bed1), rgb(0xe3e7f2), 0); tbox(0, 2.f, 0, .9f, 1.5f, .7f, .7f, .5f, T_W, T_W, rgb(0xe0a83a), rgb(0xffd66b), 0); tbox(0, 3.5f, 0, .5f, .6f, .5f, .45f, .45f, T_W, T_W, rgb(0xe8b142), rgb(0xffdf85), 0); tbox(.62f, 2.9f, 0, .3f, 1.7f, .3f, .2f, .2f, T_W, T_W, rgb(0xe8b142), rgb(0xffdf85), 0); }
static void m_igloo(void) { ball(8, 0, .9f, 0, 2.5f, 2.4f, T_TILE, rgb(0xe4f1ff), rgb(0xffffff)); tbox(0, 0, 2.2f, 1.7f, 1.5f, 1.7f, 1.3f, 1.7f, T_TILE, T_W, rgb(0xd5e8fb), WH, NF | NB); quad((const float[4][3]){ { -.8f, 0, 3.f }, { .8f, 0, 3.f }, { .62f, 1.45f, 3.f }, { -.62f, 1.45f, 3.f } }, T_W, rgb(0x33507f), .8f, 1); }
static void m_billboard(void) { for (int k = 0; k < 2; k++) box(k ? 2.f : -2.f, 0, 0, .3f, 3.f, .3f, rgb(0x59627f)); tbox(0, 2.6f, 0, 7.4f, 3.7f, .5f, 7.4f, .5f, T_AD, T_W, WH, rgb(0xe9e9f2), 0); }
static void m_crane(void) { tbox(0, 0, 0, 2.6f, 1.f, 2.6f, 2.6f, 2.6f, T_W, T_W, rgb(0x9aa2b8), rgb(0xb9c0d4), 0); tbox(0, 1, 0, 1.f, 13.f, 1.f, 1, 1, T_STRIPE, T_W, rgb(0xffd23c), rgb(0xffd23c), 0); tbox(2.6f, 14.f, 0, 10.f, .8f, .8f, 10, .8f, T_W, T_W, rgb(0xffc61e), rgb(0xffe066), 0); tbox(-1.9f, 12.9f, 0, 1.3f, 1.2f, 1.1f, 1.3f, 1.1f, T_W, T_W, rgb(0x7b849c), rgb(0x99a2b9), 0); tbox(0, 14.8f, 0, .9f, 1.7f, .9f, .2f, .2f, T_W, T_W, rgb(0xffc61e), rgb(0xffe066), 0); box(6.4f, 9.6f, 0, .1f, 4.4f, .1f, rgb(0x3f465e)); tbox(6.4f, 8.8f, 0, 1.2f, .9f, 1.2f, 1.2f, 1.2f, T_CRATE, T_CRATE, rgb(0xd9a062), rgb(0xf3c184), 0); }
static void m_tank(void) { for (int k = 0; k < 4; k++) tbox(k & 1 ? 1.5f : -1.5f, 0, k & 2 ? 1.5f : -1.5f, .3f, 5.f, .3f, .3f, .3f, T_W, T_W, rgb(0x7a6b66), rgb(0x7a6b66), NT); prism(9, 0, 4.8f, 0, 2.6f, 2.6f, 3.6f, T_TILE, rgb(0xd9925f), (col){ 0 }); prism(9, 0, 8.4f, 0, 3.f, .1f, 1.8f, T_W, rgb(0x6f7ea8), (col){ 0 }); }
static void m_stop(void) { tbox(0, 2.3f, 0, 3.8f, .2f, 1.7f, 3.8f, 1.7f, T_W, T_W, rgb(0x3b78ff), rgb(0x5f95ff), 0); tbox(0, .2f, -.7f, 3.5f, 2.1f, .1f, 3.5f, .1f, T_CARGL, T_W, rgb(0xdff2ff), WH, NT); box(1.7f, 0, .6f, .14f, 2.3f, .14f, rgb(0x8c94ab)); box(-1.7f, 0, .6f, .14f, 2.3f, .14f, rgb(0x8c94ab)); box(0, .4f, -.4f, 2.6f, .14f, .5f, rgb(0xffb03a)); }

static void m_house(void) { tinted(1); tbox(0, 0, 0, 8.4f, 3.9f, 6.8f, 8.4f, 6.8f, T_HOUSE, T_W, WH, WH, NT); tinted(0); gable(0, 3.8f, 0, 8.4f, 6.8f, 3.f, T_TILE, rgb(0xe2604c), rgb(0xf5efe6)); tbox(2.4f, 4.6f, -1.2f, .9f, 2.7f, .9f, .9f, .9f, T_W, T_W, rgb(0xb5644a), rgb(0x54382f), 0); }
static void m_villa(void) { tinted(1); tbox(-1.f, 0, 0, 6.4f, 6.8f, 6.8f, 6.4f, 6.8f, T_FLAT, T_W, WH, WH, NT); tbox(3.6f, 0, .6f, 3.2f, 3.1f, 5.6f, 3.2f, 5.6f, T_HOUSE, T_ROOF, WH, WH, NL); tinted(0); tbox(-1, 6.8f, 0, 7.4f, 2.4f, 7.8f, .6f, 1.4f, T_TILE, T_W, rgb(0x5f86c9), rgb(0x7ba0de), 0); }
static void m_shop(void) { tinted(1); tbox(0, 0, 0, 10.f, 4.8f, 8.f, 10, 8, T_SHOP, T_ROOF, WH, WH, 0); tinted(0); tbox(0, 4.8f, 3.6f, 6.4f, 1.6f, .5f, 6.4f, .5f, T_AD, T_W, WH, WH, 0); tbox(-2.8f, 4.8f, -1.6f, 1.6f, 1.2f, 1.6f, 1.6f, 1.6f, T_W, T_W, rgb(0xc9cedd), rgb(0xe9edf6), 0); }
static void m_cafe(void) { tinted(1); tbox(0, 0, 0, 8.6f, 4.4f, 7.4f, 8.6f, 7.4f, T_SHOP, T_ROOF, WH, WH, 0); tinted(0); prism(7, 0, 4.4f, 0, .9f, 1.35f, 2.2f, T_W, WH, rgb(0x7a4a2c)); prism(7, 0, 6.6f, 0, 1.5f, 1.3f, .35f, T_W, rgb(0x3fae7a), rgb(0x5fd39a)); }
static void m_apart(void) { tinted(1); tbox(0, 0, 0, 11.f, 12.f, 9.4f, 11, 9.4f, T_FLAT, T_ROOF, WH, WH, 0); tinted(0); tbox(0, 11.9f, 0, 11.6f, .6f, 10.f, 11.6f, 10.f, T_W, T_ROOF, rgb(0xf5f2ec), WH, 0); tbox(0, 0, 4.9f, 2.4f, 2.8f, .5f, 2.4f, .5f, T_W, T_W, rgb(0x8a4a3a), rgb(0xf5f2ec), NB); }
static void m_brick(void) { tinted(1); tbox(0, 0, 0, 10.4f, 10.4f, 10.4f, 10.4f, 10.4f, T_ARCH, T_W, WH, WH, NT); tbox(0, 10.4f, 0, 10.4f, 7.f, 10.4f, 10.4f, 10.4f, T_ARCH, T_ROOF, WH, WH, 0); tinted(0); prism(7, 2.4f, 17.4f, -2.f, 1.5f, 1.5f, 2.2f, T_TILE, rgb(0xb98055), (col){ 0 }); prism(7, 2.4f, 19.6f, -2.f, 1.8f, .05f, 1.2f, T_W, rgb(0x7c88a8), (col){ 0 }); }
static void m_office(void) { tinted(1); tbox(0, 0, 0, 12.f, 12.f, 10.6f, 12, 10.6f, T_RIB, T_W, WH, WH, NT); tbox(0, 12, 0, 12.f, 12.f, 10.6f, 12, 10.6f, T_RIB, T_ROOF, WH, WH, 0); tinted(0); tbox(0, 24, 0, 5.f, 2.2f, 4.f, 5, 4, T_W, T_W, rgb(0xc9cedd), rgb(0xe9edf6), 0); }
static void m_tower(void) { tinted(1); tbox(0, 0, 0, 12.4f, 14.f, 12.4f, 12.4f, 12.4f, T_GLASS, T_ROOF, WH, WH, 0); tbox(0, 14, 0, 10.f, 13.f, 10.f, 10, 10, T_GLASS, T_ROOF, WH, WH, 0); tbox(0, 27, 0, 7.4f, 9.f, 7.4f, 7.4f, 7.4f, T_GLASS, T_ROOF, WH, WH, 0); tinted(0); prism(4, 0, 36, 0, .4f, .08f, 6.f, T_W, rgb(0xff5a5f), (col){ 0 }); }
static void m_sky(void) { tinted(1); for (int k = 0; k < 3; k++) tbox(0, k * 14.f, 0, 12.6f - k * 1.5f, 14.f, 12.6f - k * 1.5f, 11.1f - k * 1.5f, 11.1f - k * 1.5f, k == 1 ? T_RIB : T_GLASS, T_W, WH, WH, NT); tinted(0); tbox(0, 42, 0, 8.1f, 7.f, 8.1f, .5f, .5f, T_W, T_W, rgb(0x59d0e8), rgb(0x9af0ff), 0); prism(4, 0, 48.5f, 0, .3f, .05f, 5.f, T_W, rgb(0xf5f7fc), (col){ 0 }); }
static void m_lighthouse(void) { prism(9, 0, 0, 0, 3.4f, 3.f, 1.2f, T_W, rgb(0xb9c0d4), rgb(0xd5daea)); prism(9, 0, 1.2f, 0, 2.4f, 1.6f, 14.f, T_STRIPE, WH, (col){ 0 }); prism(9, 0, 15.2f, 0, 2.3f, 2.3f, .4f, T_W, rgb(0x4a5472), rgb(0x6b7698)); prism(7, 0, 15.6f, 0, 1.2f, 1.2f, 2.f, T_W, rgb(0xfff2a0), (col){ 0 }); prism(9, 0, 17.6f, 0, 1.8f, .1f, 1.7f, T_W, rgb(0xff4f58), (col){ 0 }); }
static void m_wheel(void)
{
    static const unsigned c[8] = { 0xff5a5f, 0xffc93c, 0x4fd07a, 0x3bb4ff, 0xb98cff, 0xff8fbd, 0xff9a3c, 0x59e0d8 };
    tbox(0, 0, 0, 9.f, .8f, 5.f, 9, 5, T_W, T_W, rgb(0x6b7698), rgb(0x8c97b8), 0);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; quad((const float[4][3]){ { s * 4.f - .4f, .8f, 1.3f }, { s * 4.f + .4f, .8f, 1.3f }, { .3f, 11.4f, 1.f }, { -.3f, 11.4f, 1.f } }, T_W, rgb(0xe9edf6), .85f, 1); }
    for (int k = 0; k < 16; k++) { float a = k * (float)M_PI / 8, b = a + (float)M_PI / 8, r0 = 8.f, r1 = 8.8f; quad((const float[4][3]){ { cosf(a) * r0, 11 + sinf(a) * r0, 0 }, { cosf(a) * r1, 11 + sinf(a) * r1, 0 }, { cosf(b) * r1, 11 + sinf(b) * r1, 0 }, { cosf(b) * r0, 11 + sinf(b) * r0, 0 } }, T_W, rgb(k & 1 ? 0xffffff : 0xff6f91), 1, 1); }
    for (int k = 0; k < 4; k++) { float a = k * (float)M_PI / 4, x = cosf(a), y = sinf(a), w = .16f; quad((const float[4][3]){ { -x * 8 + y * w, 11 - y * 8 - x * w, 0 }, { x * 8 + y * w, 11 + y * 8 - x * w, 0 }, { x * 8 - y * w, 11 + y * 8 + x * w, 0 }, { -x * 8 - y * w, 11 - y * 8 + x * w, 0 } }, T_W, rgb(0xd5daea), 1, 1); }
    for (int k = 0; k < 8; k++) { float a = k * (float)M_PI / 4 + .2f; tbox(cosf(a) * 8.4f, 11 + sinf(a) * 8.4f - 1.5f, .1f, 1.5f, 1.3f, 1.5f, 1.2f, 1.2f, T_W, T_W, rgb(c[k]), mulc(rgb(c[k]), 1.1f), NB | NL); }
}
static void m_cabin(void) { tbox(0, 0, 0, 7.4f, 3.2f, 6.2f, 7.4f, 6.2f, T_HOUSE, T_W, rgb(0xc98a58), WH, NT); gable(0, 3.1f, 0, 7.4f, 6.2f, 3.6f, T_W, rgb(0xf5faff), rgb(0xa9713f)); tbox(-2.2f, 4.2f, -1.f, .9f, 2.7f, .9f, .9f, .9f, T_TILE, T_W, rgb(0x9aa2b8), WH, 0); }
static void m_xmas(void)
{
    prism(6, 0, 0, 0, .7f, .6f, 1.8f, T_W, rgb(0x8a5d3c), (col){ 0 });
    for (int k = 0; k < 4; k++) prism(8, 0, 1.6f + k * 2.9f, 0, 4.6f - k, 1.4f - k * .42f, 3.8f, T_LEAF, mulc(rgb(0x3fae5a), .88f + k * .08f), (col){ 0 });
    static const unsigned c[5] = { 0xff4f58, 0xffd23c, 0x4fb8ff, 0xff8fd0, 0xffffff };
    for (int k = 0; k < 14; k++) {                      /* baubles: diamonds standing off the branches */
        float y = 2.3f + k * .82f, r = 4.75f - k * .3f, a = (float)M_PI / 2 + sinf(k * 2.2f) * 1.15f, x = cosf(a) * r, z = sinf(a) * r, q = .42f;
        quad((const float[4][3]){ { x, y - q, z }, { x + q, y, z }, { x, y + q, z - .1f }, { x - q, y, z } }, T_W, rgb(c[k % 5]), 1, 1);
    }
    tbox(0, 13.8f, 0, 1.7f, 1.7f, .4f, 1.7f, .4f, T_W, T_W, rgb(0xffe14d), rgb(0xfff09a), 0);
}
static void m_neon(void) { tinted(1); tbox(0, 0, 0, 11.f, 12.f, 10.f, 11, 10, T_ARCH, T_W, WH, WH, NT); tbox(0, 12, 0, 11.f, 12.f, 10.f, 11, 10, T_FLAT, T_ROOF, WH, WH, 0); tinted(0); tbox(0, 13.5f, 5.2f, 7.f, 7.f, .5f, 7, .5f, T_NEON, T_W, WH, rgb(0xff4fd8), NB); tbox(5.8f, 6.f, 1.f, .8f, 12.f, 3.f, .8f, 3, T_W, T_W, rgb(0x5ff2ff), WH, NL); tbox(0, 24, 0, 11.3f, .5f, 10.3f, 11.3f, 10.3f, T_W, T_ROOF, rgb(0xff4fd8), WH, NT); }
static void m_arcade(void) { tinted(1); tbox(0, 0, 0, 9.6f, 6.f, 8.f, 9.6f, 8, T_SHOP, T_ROOF, WH, WH, 0); tinted(0); tbox(0, 6.f, 3.f, 5.4f, 5.4f, .6f, 5.4f, .6f, T_NEON, T_W, WH, rgb(0xff4fd8), 0); }
static void m_stadium(void)
{
    int n = 14; for (int k = 0; k < n; k++) { float a = k * 2 * (float)M_PI / n, b = a + 2 * (float)M_PI / n, X = 13.6f, Z = 11.f, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
        quad((const float[4][3]){ { cb * X, 0, sb * Z }, { ca * X, 0, sa * Z }, { ca * X * 1.05f, 7, sa * Z * 1.05f }, { cb * X * 1.05f, 7, sb * Z * 1.05f } }, k & 1 ? T_RIB : T_ARCH, rgb(0xf5f7fc), .8f, 1);
        quad((const float[4][3]){ { cb * X * 1.05f, 7, sb * Z * 1.05f }, { ca * X * 1.05f, 7, sa * Z * 1.05f }, { ca * X * .58f, 1.f, sa * Z * .58f }, { cb * X * .58f, 1.f, sb * Z * .58f } }, T_W, rgb(k % 3 ? k & 1 ? 0x3b78ff : 0x5f95ff : 0xffc93c), 1, .8f); }
    quad((const float[4][3]){ { -7.6f, .3f, 6.2f }, { 7.6f, .3f, 6.2f }, { 7.6f, .3f, -6.2f }, { -7.6f, .3f, -6.2f } }, T_W, rgb(0x6fd05a), 1, 1);
    quad((const float[4][3]){ { -.2f, .5f, 5.f }, { .2f, .5f, 5.f }, { .2f, .5f, -5.f }, { -.2f, .5f, -5.f } }, T_W, WH, 1, 1);
}

/* ---- in every city ---- */
static void m_ball(void) { static const unsigned c[3] = { 0xff5a5f, 0xffffff, 0x3bb4ff }; for (int j = 0; j < 3; j++) { static const float r[4] = { .2f, .46f, .46f, .2f }, y[4] = { 0, .28f, .62f, .9f }; for (int k = 0; k < 6; k++) { float a = k * (float)M_PI / 3, b = a + (float)M_PI / 3; quad((const float[4][3]){ { cosf(b) * r[j], y[j], sinf(b) * r[j] }, { cosf(a) * r[j], y[j], sinf(a) * r[j] }, { cosf(a) * r[j + 1], y[j + 1], sinf(a) * r[j + 1] }, { cosf(b) * r[j + 1], y[j + 1], sinf(b) * r[j + 1] } }, T_W, rgb(c[k % 3]), .92f, 1); } } prism(6, 0, .88f, 0, .2f, .19f, .03f, T_W, rgb(0xffffff), rgb(0xffe14d)); }
static void m_dog(void) { tinted(1); tbox(0, .3f, -.05f, .36f, .36f, .8f, .32f, .74f, T_W, T_W, WH, WH, 0); tbox(0, .52f, .48f, .36f, .36f, .38f, .32f, .34f, T_W, T_W, WH, WH, 0); tinted(0); tbox(0, .54f, .74f, .18f, .16f, .2f, .16f, .18f, T_W, T_W, rgb(0x3a2c30), rgb(0x5a4448), NB); for (int k = 0; k < 2; k++) { tbox(k ? .2f : -.2f, .62f, .44f, .08f, .34f, .2f, .06f, .14f, T_W, T_W, rgb(0x8a5a3c), rgb(0x8a5a3c), 0); tbox(0, 0, k ? .24f : -.32f, .34f, .32f, .13f, .34f, .13f, T_W, T_W, rgb(0xe9d9c4), WH, NT); } tbox(0, .6f, -.5f, .1f, .34f, .12f, .06f, .08f, T_W, T_W, rgb(0x8a5a3c), rgb(0x8a5a3c), 0); }
static void m_scooter(void) { tinted(1); box(0, .16f, 0, .32f, .1f, 1.3f, WH); tbox(0, .2f, .6f, .12f, 1.1f, .12f, .1f, .1f, T_W, T_W, WH, WH, 0); tinted(0); box(0, 1.24f, .6f, .8f, .1f, .1f, rgb(0x3a4468)); for (int k = 0; k < 2; k++) tbox(0, 0, k ? .62f : -.6f, .14f, .32f, .34f, .14f, .22f, T_W, T_W, rgb(0x262b40), rgb(0x49506e), 0); }
static void m_slide(void)
{
    for (int k = 0; k < 2; k++) { box(k ? .5f : -.5f, 0, -1.1f, .14f, 2.6f, .14f, rgb(0x3b78ff)); quad((const float[4][3]){ { k ? .62f : -.5f, 1.55f, -.8f }, { k ? .62f : -.5f, .1f, 1.7f }, { k ? .62f : -.5f, .5f, 1.7f }, { k ? .62f : -.5f, 1.95f, -.8f } }, T_W, rgb(0xffb62e), .9f, 1); }
    tinted(1); quad((const float[4][3]){ { -.5f, .12f, 1.7f }, { .5f, .12f, 1.7f }, { .5f, 1.6f, -.8f }, { -.5f, 1.6f, -.8f } }, T_W, WH, 1, .92f); tbox(0, 1.5f, -1.1f, 1.3f, .16f, .8f, 1.3f, .8f, T_W, T_W, WH, WH, 0); tinted(0);
    tbox(0, 2.5f, -1.1f, 1.6f, .7f, 1.2f, .1f, .1f, T_W, T_W, rgb(0xff5a5f), rgb(0xff5a5f), NT); for (int k = 0; k < 3; k++) box(0, .3f + k * .42f, -1.6f, 1.f, .1f, .1f, rgb(0xb9c0d4));
}
static void m_pool(void) { tbox(0, 0, 0, 7.2f, .34f, 4.8f, 7.f, 4.6f, T_W, T_W, rgb(0xf5efe6), rgb(0xffffff), 0); quad((const float[4][3]){ { -3.f, .4f, 1.8f }, { 3.f, .4f, 1.8f }, { 3.f, .4f, -1.8f }, { -3.f, .4f, -1.8f } }, T_W, rgb(0x4fd0f5), 1, .86f); tinted(1); prism(8, 1.3f, .42f, .4f, .75f, .62f, .22f, T_STRIPE, WH, rgb(0x5fd8f8)); tinted(0); tbox(-2.9f, .3f, -1.6f, .9f, .5f, 1.f, .9f, 1.f, T_W, T_W, rgb(0xd5daea), WH, 0); tbox(-2.2f, .8f, -1.6f, 2.3f, .1f, .7f, 2.3f, .7f, T_W, T_W, rgb(0xff8a5c), rgb(0xffb08a), 0); }
static void m_balloon(void) { tinted(1); static const float r[5] = { .5f, 1.9f, 2.6f, 2.1f, .5f }, y[5] = { 3.4f, 5.1f, 7.2f, 9.1f, 10.1f }; for (int j = 0; j < 4; j++) for (int k = 0; k < 8; k++) { float a = k * (float)M_PI / 4, b = a + (float)M_PI / 4; tinted((k + j) & 1); quad((const float[4][3]){ { cosf(b) * r[j], y[j], sinf(b) * r[j] }, { cosf(a) * r[j], y[j], sinf(a) * r[j] }, { cosf(a) * r[j + 1], y[j + 1], sinf(a) * r[j + 1] }, { cosf(b) * r[j + 1], y[j + 1], sinf(b) * r[j + 1] } }, T_W, (k + j) & 1 ? WH : rgb(0xfff4dc), .9f, 1); } tinted(0); tbox(0, .1f, 0, 1.2f, 1.f, 1.2f, 1.4f, 1.4f, T_CRATE, T_W, rgb(0xd9a062), rgb(0x6b4226), 0); for (int k = 0; k < 2; k++) box(k ? .6f : -.6f, 1.f, 0, .08f, 2.6f, .08f, rgb(0x6b4226)); }

/* ---- the canyon town ---- */
static void m_cactus(void) { col g = rgb(0x4fa868), h = rgb(0x7fd08a); prism(6, 0, 0, 0, .34f, .3f, 2.9f, T_W, g, (col){ 0 }); prism(6, 0, 2.9f, 0, .3f, .1f, .24f, T_W, h, h); tbox(.55f, 1.2f, 0, .7f, .34f, .36f, .7f, .36f, T_W, T_W, g, h, NL); tbox(.78f, 1.5f, 0, .34f, .95f, .36f, .26f, .28f, T_W, T_W, g, h, 0); tbox(-.52f, .85f, 0, .66f, .32f, .34f, .66f, .34f, T_W, T_W, g, h, NR); tbox(-.72f, 1.1f, 0, .32f, .8f, .34f, .24f, .26f, T_W, T_W, g, h, 0); tbox(0, 3.1f, 0, .26f, .2f, .26f, .36f, .36f, T_W, T_W, rgb(0xff6fa8), rgb(0xffa0c8), 0); }
static void m_boulder(void) { tinted(1); tbox(-.1f, 0, 0, 2.6f, 1.f, 2.1f, 2.3f, 1.8f, T_W, T_W, rgb(0xe0d8d0), WH, NT); tbox(-.1f, 1.f, 0, 2.3f, .75f, 1.8f, 1.1f, .8f, T_W, T_W, rgb(0xf0e8e0), WH, 0); tbox(1.1f, 0, .7f, 1.1f, .8f, 1.f, .5f, .5f, T_W, T_W, rgb(0xd8d0c8), WH, 0); }
static void m_tumble(void) { ball(6, 0, .5f, 0, .56f, .62f, T_CRATE, rgb(0xc89a5a), rgb(0xe0b878)); }
static void m_hay(void) { prism(8, 0, 0, 0, .95f, .95f, 1.3f, T_TILE, rgb(0xf0c85a), rgb(0xffe08a)); }
static void m_wagon(void)
{
    tbox(0, .7f, 0, 1.7f, .8f, 3.4f, 1.8f, 3.6f, T_CRATE, T_W, rgb(0xb9793f), rgb(0x8a5a34), 0); static const float x[5] = { .95f, .9f, 0, -.9f, -.95f }, y[5] = { 1.5f, 2.4f, 3.f, 2.4f, 1.5f };
    for (int k = 0; k < 4; k++) quad((const float[4][3]){ { x[k], y[k], 1.7f }, { x[k], y[k], -1.7f }, { x[k + 1], y[k + 1], -1.7f }, { x[k + 1], y[k + 1], 1.7f } }, T_W, k == 1 || k == 2 ? rgb(0xfff8ea) : rgb(0xf0e2c8), .94f, 1);
    for (int k = 0; k < 2; k++) { float z = k ? -1.7f : 1.7f, s = k ? -1 : 1; quad((const float[4][3]){ { -.9f * s, 1.5f, z }, { .9f * s, 1.5f, z }, { .85f * s, 2.4f, z }, { -.85f * s, 2.4f, z } }, T_W, rgb(0x6b5a4c), 1, 1); quad((const float[4][3]){ { -.85f * s, 2.4f, z }, { .85f * s, 2.4f, z }, { 0, 3.f, z }, { 0, 3.f, z } }, T_W, rgb(0x7d6a5a), 1, 1); }
    for (int k = 0; k < 4; k++) { float s = k & 1 ? 1 : -1, z = k & 2 ? 1.2f : -1.2f; float v[4][3] = { { s * 1.06f, 0, z }, { s * 1.06f, .72f, z - .72f * s }, { s * 1.06f, 1.44f, z }, { s * 1.06f, .72f, z + .72f * s } }; quad((const float (*)[3])v, T_W, rgb(0x6b4226), 1, 1); float q[4][3] = { { s * 1.1f, .3f, z }, { s * 1.1f, .72f, z - .42f * s }, { s * 1.1f, 1.14f, z }, { s * 1.1f, .72f, z + .42f * s } }; quad((const float (*)[3])q, T_W, rgb(0xe0a05c), 1, 1); }
}
static void m_adobe(void) { tinted(1); tbox(-.8f, 0, 0, 7.4f, 3.8f, 6.8f, 7.f, 6.4f, T_HOUSE, T_W, WH, WH, 0); tbox(-1.4f, 3.8f, -.8f, 4.6f, 2.7f, 4.6f, 4.3f, 4.3f, T_HOUSE, T_W, WH, WH, 0); tbox(3.7f, 0, .8f, 2.6f, 2.6f, 4.6f, 2.4f, 4.4f, T_W, T_W, WH, WH, NL); tinted(0); for (int k = 0; k < 5; k++) box(-3.6f + k * 1.4f, 3.2f, 3.35f, .24f, .24f, .6f, rgb(0x7a4a2c)); tbox(3.7f, 2.6f, .8f, 3.f, .3f, 5.f, 3, 5, T_STRIPE, T_STRIPE, rgb(0xffb27a), rgb(0xffe0b0), 0); }
static void m_saloon(void) { tinted(1); tbox(0, 0, -.6f, 9.6f, 4.8f, 7.f, 9.6f, 7.f, T_SHOP, T_ROOF, WH, WH, 0); tbox(0, 4.6f, 2.8f, 10.2f, 2.6f, .5f, 10.2f, .5f, T_CRATE, T_W, WH, WH, 0); tbox(0, 7.2f, 2.8f, 5.4f, 1.3f, .5f, 3.4f, .5f, T_CRATE, T_W, WH, WH, 0); tinted(0); tbox(0, 5.1f, 3.1f, 4.4f, 1.8f, .3f, 4.4f, .3f, T_STARS, T_W, rgb(0xffe9a0), WH, NB); tbox(0, 3.f, 3.9f, 10.f, .3f, 2.f, 10, 2, T_W, T_TILE, rgb(0x8a5a34), rgb(0xc07a48), 0); for (int k = 0; k < 4; k++) box(-4.5f + k * 3.f, 0, 4.6f, .26f, 3.f, .26f, rgb(0x8a5a34)); }
static void m_windmill(void)
{
    for (int k = 0; k < 4; k++) { float s = k & 1 ? 1 : -1, z = k & 2 ? 1 : -1; tbox(s * .9f, 0, z * .9f, .34f, 9.4f, .34f, .3f, .3f, T_W, T_W, rgb(0x9a6a43), rgb(0x9a6a43), NT); }
    for (int k = 0; k < 3; k++) box(0, 1.8f + k * 2.8f, .92f, 2.f, .24f, .2f, rgb(0xb98455)); tbox(0, 9.3f, 0, 2.4f, .5f, 2.4f, 1.4f, 1.4f, T_W, T_W, rgb(0x9a6a43), rgb(0xc89a6a), 0); tbox(0, 9.8f, -1.f, .5f, .7f, 3.f, .5f, 2.8f, T_W, T_W, rgb(0x6f7ea8), rgb(0x99a8d0), 0);
    for (int k = 0; k < 8; k++) { float a = k * (float)M_PI / 4, c = cosf(a), s = sinf(a), w = .3f, v = .95f; quad((const float[4][3]){ { c * .5f + s * w, 10.2f + s * .5f - c * w, .7f }, { c * 3.1f + s * v, 10.2f + s * 3.1f - c * v, .7f }, { c * 3.1f - s * v, 10.2f + s * 3.1f + c * v, .8f }, { c * .5f - s * w, 10.2f + s * .5f + c * w, .8f } }, T_W, rgb(k & 1 ? 0xffffff : 0xff6a5c), 1, 1); }
}
static void m_mesa(void) { static const float r[5] = { 12.4f, 10.6f, 9.8f, 8.f, 7.4f }, y[5] = { 0, 4.2f, 9.f, 12.6f, 17.f }; static const unsigned c[4] = { 0xc4683f, 0xe08a5a, 0xc96f45, 0xeda070 }; for (int j = 0; j < 4; j++) for (int k = 0; k < 9; k++) { float a = k * 2 * (float)M_PI / 9 + .2f, b = a + 2 * (float)M_PI / 9; static const float w[9] = { 1, .9f, 1.05f, .94f, 1.02f, .88f, 1.06f, .95f, .92f }; float p = w[k], q = w[(k + 1) % 9]; quad((const float[4][3]){ { cosf(b) * r[j] * q, y[j], sinf(b) * r[j] * q }, { cosf(a) * r[j] * p, y[j], sinf(a) * r[j] * p }, { cosf(a) * r[j + 1] * p, y[j + 1], sinf(a) * r[j + 1] * p }, { cosf(b) * r[j + 1] * q, y[j + 1], sinf(b) * r[j + 1] * q } }, T_W, rgb(c[j]), .94f, 1); } prism(9, 0, 16.6f, 0, 7.f, 6.6f, .4f, T_W, rgb(0xeda070), rgb(0xf5b888)); tbox(2.f, 17.f, 1.4f, .5f, 2.4f, .5f, .4f, .4f, T_W, T_W, rgb(0x4fa868), rgb(0x7fd08a), 0); tbox(-2.4f, 17.f, -1.f, 2.6f, 1.6f, 2.f, 1.2f, 1.f, T_W, T_W, rgb(0xc96f45), rgb(0xf5b888), 0); }

/* ---- the town of sweets ---- */
static void m_lolly(void)
{
    prism(5, 0, 0, 0, .13f, .13f, 2.4f, T_W, rgb(0xfff8ea), (col){ 0 });
    for (int k = 0; k < 8; k++) { float a = k * (float)M_PI / 4, b = a + (float)M_PI / 4, R = 1.15f, y = 3.3f; tinted(k & 1); col c = WH; quad((const float[4][3]){ { 0, y, .26f }, { cosf(a) * R, y + sinf(a) * R, .16f }, { cosf(b) * R, y + sinf(b) * R, .16f }, { cosf(b) * R, y + sinf(b) * R, .16f } }, T_W, c, 1, 1); quad((const float[4][3]){ { cosf(a) * R, y + sinf(a) * R, .16f }, { cosf(a) * R, y + sinf(a) * R, -.16f }, { cosf(b) * R, y + sinf(b) * R, -.16f }, { cosf(b) * R, y + sinf(b) * R, .16f } }, T_W, c, .86f, .86f); quad((const float[4][3]){ { 0, y, -.26f }, { cosf(b) * R, y + sinf(b) * R, -.16f }, { cosf(a) * R, y + sinf(a) * R, -.16f }, { cosf(a) * R, y + sinf(a) * R, -.16f } }, T_W, c, 1, 1); }
    tinted(0);
}
static void m_gumdrop(void) { tinted(1); prism(7, 0, 0, 0, .8f, .66f, .7f, T_LEAF, WH, (col){ 0 }); prism(7, 0, .7f, 0, .66f, .26f, .42f, T_LEAF, WH, WH); }
static void m_cane(void) { tbox(0, 0, 0, .34f, 3.6f, .34f, .34f, .34f, T_STRIPE, T_W, WH, WH, NT); tbox(0, 3.6f, .22f, .34f, .5f, .8f, .34f, .5f, T_W, T_W, WH, WH, 0); tbox(0, 4.f, .7f, .34f, .34f, .9f, .34f, .7f, T_W, T_W, rgb(0xff4f58), rgb(0xff7a80), 0); tbox(0, 3.1f, 1.16f, .34f, 1.f, .34f, .34f, .34f, T_STRIPE, T_W, WH, WH, 0); tbox(0, 2.66f, 1.16f, .5f, .44f, .5f, .4f, .4f, T_W, T_W, rgb(0xfff2a8), rgb(0xffe27a), 0); }
static void m_cupcake(void) { tinted(1); prism(10, 0, 0, 0, 1.7f, 2.3f, 1.9f, T_STRIPE, WH, (col){ 0 }); tinted(0); prism(10, 0, 1.9f, 0, 2.6f, 2.f, .9f, T_W, rgb(0xff9ac6), (col){ 0 }); prism(9, 0, 2.8f, 0, 2.05f, 1.2f, .85f, T_W, rgb(0xffb8d8), (col){ 0 }); prism(8, 0, 3.6f, 0, 1.25f, .4f, .8f, T_W, rgb(0xffd4e8), rgb(0xffe8f3)); ball(6, 0, 4.75f, 0, .5f, .5f, T_W, rgb(0xff3b4e), rgb(0xff8a90)); }
static void m_ginger(void)
{
    tbox(0, 0, 0, 7.6f, 3.6f, 6.4f, 7.6f, 6.4f, T_HOUSE, T_W, rgb(0xd0894a), WH, NT); gable(0, 3.5f, 0, 7.6f, 6.4f, 3.5f, T_W, rgb(0xffffff), rgb(0xc07a3e));
    static const unsigned c[5] = { 0xff5a7a, 0x5fd0ff, 0xffd23c, 0x7fdc6a, 0xb98cff };
    for (int k = 0; k < 5; k++) { float x = -3.2f + k * 1.6f, y = 4.3f + (k & 1) * 1.1f, z = 3.2f - (k & 1) * 1.1f; tbox(x, y, z, .75f, .5f, .75f, .4f, .4f, T_W, T_W, rgb(c[k]), mulc(rgb(c[k]), 1.12f), NB); }
    for (int k = 0; k < 2; k++) box(k ? 3.7f : -3.7f, 0, 3.2f, .4f, 3.6f, .4f, rgb(0xffffff)); tbox(-2.2f, 4.8f, -1.2f, .9f, 2.6f, .9f, .9f, .9f, T_STRIPE, T_W, WH, WH, 0);
}
static void m_cake(void)
{
    static const float R[3] = { 5.6f, 4.1f, 2.6f }; static const unsigned c[3] = { 0xffc9e0, 0xfff0c4, 0xbfe8ff };
    for (int k = 0; k < 3; k++) { float y = k * 4.6f; prism(7, 0, y, 0, R[k], R[k], 3.5f, T_W, rgb(c[k]), (col){ 0 }); prism(7, 0, y + 3.5f, 0, R[k] * 1.05f, R[k] * .98f, 1.1f, T_W, WH, k == 2 ? WH : rgb(0xfff8f2)); }
    tbox(0, 13.8f, 0, .9f, 2.4f, .9f, .9f, .9f, T_STRIPE, T_W, WH, WH, NT); tbox(0, 16.2f, 0, .7f, 1.3f, .7f, .06f, .06f, T_W, T_W, rgb(0xffb62e), rgb(0xffe14d), NT);
}
static void m_donut(void)
{
    tinted(1); tbox(0, 0, 0, 9.f, 4.6f, 7.6f, 9, 7.6f, T_SHOP, T_ROOF, WH, WH, 0); tinted(0);
    for (int k = 0; k < 10; k++) { float a = k * (float)M_PI / 5, b = a + (float)M_PI / 5, y = 7.6f, ro = 2.9f, rm = 2.1f, ri = 1.1f, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b); static const unsigned c[3] = { 0xff8fc8, 0xff9fd2, 0xffaed8 };
        quad((const float[4][3]){ { ca * ro, y + sa * ro, .3f }, { cb * ro, y + sb * ro, .3f }, { cb * rm, y + sb * rm, 1.1f }, { ca * rm, y + sa * rm, 1.1f } }, T_W, rgb(c[k % 3]), 1, 1);
        quad((const float[4][3]){ { ca * rm, y + sa * rm, 1.1f }, { cb * rm, y + sb * rm, 1.1f }, { cb * ri, y + sb * ri, .4f }, { ca * ri, y + sa * ri, .4f } }, T_W, rgb(c[(k + 1) % 3]), .92f, .92f);
        quad((const float[4][3]){ { ca * ro, y + sa * ro, .3f }, { ca * ro * .9f, y + sa * ro * .9f, -.7f }, { cb * ro * .9f, y + sb * ro * .9f, -.7f }, { cb * ro, y + sb * ro, .3f } }, T_W, rgb(0xd99a5a), 1, 1); }
}
static void m_gumball(void)
{
    prism(6, 0, 0, 0, 4.4f, 3.6f, 1.4f, T_W, rgb(0xe03a4c), rgb(0xff6a78)); prism(6, 0, 1.4f, 0, 2.6f, 3.2f, 6.2f, T_W, rgb(0xff4f5e), (col){ 0 }); tbox(0, 3.f, 2.9f, 2.f, 2.4f, .8f, 1.8f, .7f, T_W, T_W, rgb(0xd5daea), WH, NB); prism(8, 0, 7.6f, 0, 3.7f, 3.7f, .9f, T_W, rgb(0xffd23c), (col){ 0 });
    static const float r[4] = { 3.4f, 5.6f, 5.2f, 2.2f }, y[4] = { 8.4f, 11.2f, 14.8f, 17.6f }; static const unsigned c[7] = { 0xff6f91, 0x6fd0ff, 0xffdf6a, 0x8fe08a, 0xc8a0ff, 0xffa860, 0xe8f6ff };
    for (int j = 0; j < 3; j++) for (int k = 0; k < 8; k++) { float a = k * (float)M_PI / 4, b = a + (float)M_PI / 4; quad((const float[4][3]){ { cosf(b) * r[j], y[j], sinf(b) * r[j] }, { cosf(a) * r[j], y[j], sinf(a) * r[j] }, { cosf(a) * r[j + 1], y[j + 1], sinf(a) * r[j + 1] }, { cosf(b) * r[j + 1], y[j + 1], sinf(b) * r[j + 1] } }, T_W, rgb(c[(k * 3 + j * 5) % 7]), .94f, 1); }
    prism(6, 0, 17.4f, 0, 2.6f, 1.2f, 1.7f, T_W, rgb(0xff4f5e), rgb(0xffd23c));
}

/* ---- the moon base ---- */
static void m_crystal(void) { static const float P[3][5] = { { 0, 0, .42f, 1.5f, .8f }, { .5f, .25f, .28f, .9f, .5f }, { -.45f, .2f, .3f, 1.1f, .55f } }; tinted(1); for (int k = 0; k < 3; k++) { prism(5, P[k][0], 0, P[k][1], P[k][2] * .8f, P[k][2], P[k][3], T_W, k ? mulc(WH, .9f) : WH, (col){ 0 }); prism(5, P[k][0], P[k][3], P[k][1], P[k][2], .02f, P[k][4], T_W, WH, (col){ 0 }); } }
static void m_visitor(void) { tinted(1); tbox(0, .3f, 0, .5f, .6f, .36f, .34f, .28f, T_W, T_W, WH, WH, 0); tinted(0); for (int k = 0; k < 2; k++) box(k ? .14f : -.14f, 0, 0, .14f, .32f, .16f, rgb(0x5fb86a)); ball(6, 0, 1.12f, 0, .42f, .4f, T_W, rgb(0x8ff08a), rgb(0xb8ffae)); for (int k = 0; k < 2; k++) { float x = k ? .17f : -.17f; quad((const float[4][3]){ { x - .1f, 1.04f, .44f }, { x + .1f, 1.04f, .44f }, { x + .1f, 1.3f, .4f }, { x - .1f, 1.3f, .4f } }, T_W, rgb(0x1a1440), 1, 1); } box(0, 1.5f, 0, .07f, .3f, .07f, rgb(0x5fb86a)); box(0, 1.76f, 0, .2f, .2f, .2f, rgb(0xffe14d)); }
static void m_solar(void) { box(0, 0, 0, .24f, 1.3f, .24f, rgb(0x8b90aa)); for (int k = 0; k < 2; k++) { float x = k ? 1.05f : -1.05f; quad((const float[4][3]){ { x - .95f, .7f, 1.1f }, { x + .95f, .7f, 1.1f }, { x + .95f, 2.1f, -.7f }, { x - .95f, 2.1f, -.7f } }, T_GLASS, rgb(0x5f8cff), 1, 1); quad((const float[4][3]){ { x + .95f, .6f, 1.f }, { x - .95f, .6f, 1.f }, { x - .95f, 2.f, -.8f }, { x + .95f, 2.f, -.8f } }, T_W, rgb(0x6f7492), 1, 1); } box(0, 1.2f, .1f, 4.f, .12f, .14f, rgb(0xe9edf6)); }
static void m_rover(void)
{
    tinted(1); tbox(0, .7f, 0, 1.6f, .55f, 3.5f, 1.4f, 3.2f, T_W, T_W, WH, WH, 0); tinted(0); tbox(0, 1.25f, .5f, 1.3f, .8f, 1.5f, 1.f, 1.f, T_CARGL, T_W, rgb(0xffe9b0), WH, 0);
    for (int k = 0; k < 6; k++) { float x = k & 1 ? .95f : -.95f, z = (k / 2 - 1) * 1.25f; tbox(x, 0, z, .36f, .8f, .8f, .36f, .5f, T_W, T_W, rgb(0x3a3f5c), rgb(0x5d6280), k & 1 ? NL : NR); }
    box(0, 1.25f, -1.1f, .12f, 1.1f, .12f, rgb(0xd5daea)); prism(6, 0, 2.2f, -1.1f, .12f, .6f, .34f, T_W, WH, rgb(0xb9c0d4));
}
static void m_lander(void)
{
    for (int k = 0; k < 4; k++) { float s = k & 1 ? 1 : -1, z = k & 2 ? 1 : -1; tbox(s * 1.9f, 0, z * 1.9f, .9f, .2f, .9f, .8f, .8f, T_W, T_W, rgb(0xb9c0d4), rgb(0xe9edf6), 0); quad((const float[4][3]){ { s * 1.9f - .16f, .2f, z * 1.9f }, { s * 1.9f + .16f, .2f, z * 1.9f }, { s * 1.1f + .16f, 2.2f, z * 1.1f }, { s * 1.1f - .16f, 2.2f, z * 1.1f } }, T_W, rgb(0xd5daea), 1, 1); }
    prism(8, 0, 1.2f, 0, 1.7f, 2.f, 1.5f, T_TILE, rgb(0xffc23c), rgb(0xffe08a)); tinted(1); prism(8, 0, 2.7f, 0, 1.6f, 1.1f, 1.7f, T_W, WH, WH); tinted(0); tbox(0, 3.f, 1.25f, .9f, .8f, .4f, .8f, .3f, T_CARGL, T_W, WH, WH, NB); prism(6, .5f, 4.4f, 0, .1f, .5f, .4f, T_W, WH, rgb(0xb9c0d4));
}
static void m_dish(void) { prism(6, 0, 0, 0, 1.5f, .8f, 1.3f, T_W, rgb(0x8b90aa), rgb(0xc9cddd)); box(0, 1.2f, 0, .5f, 1.6f, .5f, rgb(0xb9c0d4)); for (int k = 0; k < 10; k++) { float a = k * (float)M_PI / 5, b = a + (float)M_PI / 5, R = 2.9f; float p[2][3] = { { cosf(a) * R, 3.9f + sinf(a) * R * .72f, .9f - sinf(a) * R * .69f }, { cosf(b) * R, 3.9f + sinf(b) * R * .72f, .9f - sinf(b) * R * .69f } }, m[3] = { 0, 3.f, .1f }; quad((const float[4][3]){ { m[0], m[1], m[2] }, { p[0][0], p[0][1], p[0][2] }, { p[1][0], p[1][1], p[1][2] }, { p[1][0], p[1][1], p[1][2] } }, T_W, rgb(k & 1 ? 0xffffff : 0xe3e7f2), 1, .92f); quad((const float[4][3]){ { m[0], m[1], m[2] - .1f }, { p[1][0], p[1][1], p[1][2] }, { p[0][0], p[0][1], p[0][2] }, { p[0][0], p[0][1], p[0][2] } }, T_W, rgb(0x9aa0ba), 1, 1); } tbox(0, 3.f, .3f, .16f, 2.f, .16f, .16f, .16f, T_W, T_W, rgb(0xff5a5f), rgb(0xff5a5f), 0); tbox(0, 5.f, .3f, .5f, .4f, .5f, .3f, .3f, T_W, T_W, rgb(0xff5a5f), rgb(0xff8a90), 0); }
static void m_dome(void)
{
    static const float r[4] = { 4.4f, 4.1f, 2.9f, .9f }, y[4] = { .6f, 2.4f, 4.4f, 5.4f }; prism(10, 0, 0, 0, 4.8f, 4.6f, .7f, T_W, rgb(0xd5daea), rgb(0xe9edf6));
    for (int j = 0; j < 3; j++) for (int k = 0; k < 10; k++) { float a = k * (float)M_PI / 5, b = a + (float)M_PI / 5; tinted((k + j) & 1); quad((const float[4][3]){ { cosf(b) * r[j], y[j], sinf(b) * r[j] }, { cosf(a) * r[j], y[j], sinf(a) * r[j] }, { cosf(a) * r[j + 1], y[j + 1], sinf(a) * r[j + 1] }, { cosf(b) * r[j + 1], y[j + 1], sinf(b) * r[j + 1] } }, (k + j) & 1 ? T_W : T_CARGL, (k + j) & 1 ? WH : rgb(0xe8f6ff), .92f, 1); }
    tinted(0); prism(6, 0, 5.4f, 0, .9f, .7f, .5f, T_W, rgb(0xff8a5c), rgb(0xffb08a)); tbox(0, 0, 4.7f, 2.2f, 2.3f, 1.8f, 1.8f, 1.8f, T_W, T_W, rgb(0xe9edf6), WH, NB); quad((const float[4][3]){ { -.7f, .1f, 5.62f }, { .7f, .1f, 5.62f }, { .6f, 1.8f, 5.62f }, { -.6f, 1.8f, 5.62f } }, T_W, rgb(0x3f4a78), 1, 1);
}
static void m_module(void)
{
    static const float R[3] = { 5.f, 4.4f, 3.6f }; for (int k = 0; k < 3; k++) { float y = k * 5.4f; tinted(1); prism(7, 0, y, 0, R[k], R[k], 4.4f, k & 1 ? T_RIB : T_FLAT, WH, (col){ 0 }); tinted(0); prism(7, 0, y + 4.4f, 0, R[k] * 1.08f, R[k] * .96f, 1.f, T_W, rgb(k == 1 ? 0xff8a5c : 0xd5daea), k == 2 ? rgb(0xf5f7fc) : rgb(0xe3e7f2)); }
    prism(4, 0, 16.2f, 0, .22f, .06f, 4.f, T_W, rgb(0xff5a5f), (col){ 0 });
}
static void m_rocket(void)
{
    prism(6, 0, 0, 0, 5.4f, 5.f, .8f, T_W, rgb(0x6f7492), rgb(0x9da1b6)); prism(5, 0, .8f, 0, 1.5f, 1.1f, 1.8f, T_W, rgb(0x3a3f5c), (col){ 0 });
    tinted(1); prism(7, 0, 2.6f, 0, 2.5f, 3.f, 5.f, T_W, WH, (col){ 0 }); tinted(0); prism(7, 0, 7.6f, 0, 3.f, 2.8f, 7.f, T_W, rgb(0xf5f7fc), (col){ 0 }); prism(7, 0, 14.6f, 0, 2.8f, 2.7f, 1.2f, T_W, rgb(0xffc23c), (col){ 0 }); prism(7, 0, 15.8f, 0, 2.7f, 1.8f, 3.2f, T_W, rgb(0xf5f7fc), (col){ 0 }); tinted(1); prism(7, 0, 19.f, 0, 1.8f, .1f, 3.6f, T_W, WH, (col){ 0 });
    for (int k = 0; k < 4; k++) { float a = k * (float)M_PI / 2 + .5f, c = cosf(a), s = sinf(a), w = .22f; for (int q = 0; q < 2; q++) { float e = q ? w : -w; float v[4][3] = { { c * 2.6f - s * e, 6.8f, s * 2.6f + c * e }, { c * 2.4f - s * e, 2.8f, s * 2.4f + c * e }, { c * 4.9f - s * e, .9f, s * 4.9f + c * e }, { c * 4.7f - s * e, 3.4f, s * 4.7f + c * e } }, r[4][3]; for (int m = 0; m < 4; m++) memcpy(r[m], v[q ? m : 3 - m], 12); quad((const float (*)[3])r, T_W, WH, .9f, .9f); } }
    tinted(0); for (int k = 0; k < 2; k++) { float y = k ? 12.2f : 9.4f; float v[4][3] = { { -.8f, y, 2.86f }, { .8f, y, 2.86f }, { .8f, y + 1.6f, 2.84f }, { -.8f, y + 1.6f, 2.84f } }; quad((const float (*)[3])v, T_CARGL, rgb(0xdff2ff), 1, 1); }
}
static void m_power(void) { tinted(1); prism(6, 0, .1f, 0, .12f, .85f, .85f, T_W, mulc(WH, .82f), (col){ 0 }); prism(6, 0, .95f, 0, .85f, .5f, .45f, T_W, WH, WH); tinted(0); }

/* name, builder, hole radius it needs, points, half-width x and z, height */
typedef struct { const char *name; void (*f)(void); float need; int pts; } model_t;
static const model_t MODELS[] = {
    { "PERSON", m_person, .55f, 1 }, { "CONE", m_cone, .5f, 1 }, { "HYDRANT", m_hydrant, .5f, 1 }, { "BIN", m_bin, .6f, 1 }, { "MAIL", m_mail, .6f, 1 },
    { "SIGN", m_sign, .6f, 1 }, { "GIFT", m_gift, .75f, 1 }, { "BARREL", m_barrel, .7f, 1 }, { "SNOWMAN", m_snowman, .8f, 2 }, { "FLOWERS", m_flowers, .9f, 2 },
    { "BUSH", m_bush, .95f, 2 }, { "CRATE", m_crate, .95f, 2 }, { "LAMP", m_lamp, 1.f, 3 }, { "LIGHT", m_light, .9f, 3 }, { "BENCH", m_bench, 1.1f, 2 },
    { "TABLE", m_table, 1.45f, 3 }, { "TREE", m_tree, 1.65f, 4 }, { "PINE", m_pine, 1.6f, 4 }, { "PALM", m_palm, 1.75f, 4 }, { "HEDGE", m_hedge, 1.9f, 3 }, { "FENCE", m_fence, 1.8f, 3 },
    { "CAR", m_car, 2.15f, 7 }, { "VAN", m_van, 2.45f, 9 }, { "BOAT", m_boat, 2.3f, 8 }, { "KIOSK", m_kiosk, 2.2f, 8 }, { "STOP", m_stop, 2.2f, 8 }, { "STATUE", m_statue, 2.1f, 10 },
    { "TRUCK", m_truck, 3.5f, 16 }, { "BUS", m_bus, 3.8f, 20 }, { "FOUNTAIN", m_fountain, 3.3f, 16 }, { "IGLOO", m_igloo, 3.3f, 16 }, { "TANK", m_tank, 3.4f, 20 }, { "BILLBOARD", m_billboard, 3.9f, 18 },
    { "LIGHTHOUSE", m_lighthouse, 4.f, 40 }, { "CRANE", m_crane, 4.6f, 40 }, { "CABIN", m_cabin, 5.1f, 32 }, { "XMAS", m_xmas, 5.3f, 60 }, { "HOUSE", m_house, 5.5f, 34 }, { "VILLA", m_villa, 5.9f, 42 },
    { "CAFE", m_cafe, 5.7f, 38 }, { "SHOP", m_shop, 6.3f, 44 }, { "ARCADE", m_arcade, 6.2f, 46 }, { "APART", m_apart, 7.2f, 62 }, { "BRICK", m_brick, 7.5f, 72 }, { "OFFICE", m_office, 8.f, 84 },
    { "NEON", m_neon, 8.f, 90 }, { "TOWER", m_tower, 9.f, 110 }, { "SKY", m_sky, 9.2f, 130 }, { "WHEEL", m_wheel, 9.4f, 130 }, { "STADIUM", m_stadium, 13.f, 200 },
    { "BALL", m_ball, .7f, 1 }, { "DOG", m_dog, .6f, 2 }, { "SCOOTER", m_scooter, .95f, 2 }, { "SLIDE", m_slide, 2.f, 6 }, { "POOL", m_pool, 4.3f, 18 }, { "BALLOON", m_balloon, 3.2f, 24 },
    { "CACTUS", m_cactus, 1.3f, 3 }, { "BOULDER", m_boulder, 1.8f, 4 }, { "TUMBLE", m_tumble, .8f, 2 }, { "HAY", m_hay, 1.2f, 2 }, { "WAGON", m_wagon, 2.5f, 10 }, { "ADOBE", m_adobe, 5.4f, 34 }, { "SALOON", m_saloon, 6.2f, 46 }, { "WINDMILL", m_windmill, 3.9f, 36 }, { "MESA", m_mesa, 12.f, 180 },
    { "LOLLY", m_lolly, 1.35f, 4 }, { "GUMDROP", m_gumdrop, .95f, 2 }, { "CANE", m_cane, 1.05f, 3 }, { "CUPCAKE", m_cupcake, 3.1f, 18 }, { "GINGER", m_ginger, 5.4f, 34 }, { "CAKE", m_cake, 7.2f, 76 }, { "DONUT", m_donut, 6.1f, 46 }, { "GUMBALL", m_gumball, 7.6f, 110 },
    { "CRYSTAL", m_crystal, 1.f, 3 }, { "VISITOR", m_visitor, .6f, 2 }, { "SOLAR", m_solar, 2.1f, 6 }, { "ROVER", m_rover, 2.3f, 9 }, { "LANDER", m_lander, 3.4f, 20 }, { "DISH", m_dish, 3.5f, 22 }, { "DOME", m_dome, 5.6f, 36 }, { "MODULE", m_module, 6.6f, 74 }, { "ROCKET", m_rocket, 7.4f, 130 },
    { "POWER", m_power, 99, 0 },            /* a power-up; not a thing in the city */
};
#define N_MODELS ((int)(sizeof MODELS / sizeof MODELS[0]))
