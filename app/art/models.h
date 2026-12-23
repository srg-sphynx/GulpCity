/* models.h: every object in the city, built from a few solids. Units are metres, y is up,
 * the front of a model faces +z (towards the camera). Faces are wound counter-clockwise
 * seen from outside. Colours are multiplied with the texture; TINT ones also with the
 * colour chosen for each copy. */
typedef struct { float x, y, z, nx, ny, nz, u, v; col c; int tint, limb; } mv;
static mv MV[4096]; static int nmv; static unsigned char MI[4096][3]; static int nmi;
static int tint_on, limb_on;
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
        MV[nmv + k] = (mv){ p[k][0], p[k][1], p[k][2], nx / l, ny / l, nz / l, tri && k == 2 ? (u0 + u1) / 2 : uv[k][0], uv[k][1], mulc(c, k < 2 ? lo : hi), tint_on, limb_on };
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

static void m_person(void) { tinted(1); tbox(0, .45f, 0, .62f, .75f, .42f, .5f, .34f, T_W, T_W, WH, WH, 0); tinted(0); for (int k = 0; k < 2; k++) { limb_on = 1 + k; tbox(k ? .13f : -.13f, 0, 0, .2f, .5f, .3f, .24f, .34f, T_W, T_W, rgb(0x3a4468), rgb(0x3a4468), NT | (k ? NL : NR)); } limb_on = 0; tbox(0, 1.2f, 0, .46f, .46f, .44f, .4f, .38f, T_W, T_W, rgb(0xf7c79c), rgb(0x6b4226), 0); }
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

/* ---- shapes for bones, beasts and tentacles ---- */
static void limb(int k) { limb_on = k; }                /* 1 and 2: legs, 3 and 4: arms. They swing when it walks; mkassets.c has the joints */
static void fq(float x, float y, float w, float h, float z, col c) { quad((const float[4][3]){ { x - w / 2, y, z }, { x + w / 2, y, z }, { x + w / 2, y + h, z }, { x - w / 2, y + h, z } }, T_W, c, 1, 1); }
static void f3(float x, float y, float w, float h, float z, col c) { quad((const float[4][3]){ { x - w / 2, y, z }, { x + w / 2, y, z }, { x, y + h, z }, { x, y + h, z } }, T_W, c, 1, 1); }
/* an n-sided rod from one point to another */
static void rod(int n, float ax, float ay, float az, float r0, float bx, float by, float bz, float r1, col c)
{
    float d[3] = { bx - ax, by - ay, bz - az }, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), u[3], v[3]; for (int k = 0; k < 3; k++) d[k] /= l;
    if (fabsf(d[1]) < .9f) { u[0] = d[2]; u[1] = 0; u[2] = -d[0]; } else { u[0] = 0; u[1] = -d[2]; u[2] = d[1]; }
    l = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); for (int k = 0; k < 3; k++) u[k] /= l;
    v[0] = d[1] * u[2] - d[2] * u[1]; v[1] = d[2] * u[0] - d[0] * u[2]; v[2] = d[0] * u[1] - d[1] * u[0];
    for (int k = 0; k < n; k++) {
        float a = (k + .5f) * 2 * (float)M_PI / n, b = (k + 1.5f) * 2 * (float)M_PI / n, p[4][3];
        for (int q = 0; q < 3; q++) { float A = cosf(a) * u[q] + sinf(a) * v[q], B = cosf(b) * u[q] + sinf(b) * v[q], P = q == 0 ? ax : q == 1 ? ay : az, Q = q == 0 ? bx : q == 1 ? by : bz; p[0][q] = P + A * r0; p[1][q] = P + B * r0; p[2][q] = Q + B * r1; p[3][q] = Q + A * r1; }
        quad((const float (*)[3])p, T_W, c, .9f, 1);
    }
}
/* a body part lying front to back: a box at z0 (behind) growing into another at z1 (in front); y is the middle. ends: 1 back, 2 front */
static void part(float y0, float z0, float w0, float h0, float y1, float z1, float w1, float h1, col c, int ends)
{
    float a = w0 / 2, b = w1 / 2, l0 = y0 - h0 / 2, t0 = y0 + h0 / 2, l1 = y1 - h1 / 2, t1 = y1 + h1 / 2, n = .86f;
    quad((const float[4][3]){ { b, l1, z1 }, { a, l0, z0 }, { a * n, t0, z0 }, { b * n, t1, z1 } }, T_W, c, .82f, 1);
    quad((const float[4][3]){ { -a, l0, z0 }, { -b, l1, z1 }, { -b * n, t1, z1 }, { -a * n, t0, z0 } }, T_W, c, .82f, 1);
    quad((const float[4][3]){ { -b * n, t1, z1 }, { b * n, t1, z1 }, { a * n, t0, z0 }, { -a * n, t0, z0 } }, T_W, mulc(c, 1.08f), 1, 1);
    if (ends & 2) quad((const float[4][3]){ { -b, l1, z1 }, { b, l1, z1 }, { b * n, t1, z1 }, { -b * n, t1, z1 } }, T_W, c, .84f, 1);
    if (ends & 1) quad((const float[4][3]){ { a, l0, z0 }, { -a, l0, z0 }, { -a * n, t0, z0 }, { a * n, t0, z0 } }, T_W, c, .84f, 1);
}
static void oct(float x, float y, float z, float r, int face, col c)     /* a flat eight-sided plate. face: 0 front, 1 right, 2 left, 3 up */
{
    for (int j = 0; j < 3; j++) { float p[4][3]; static const int I[3][4] = { { 0, 1, 2, 3 }, { 0, 3, 4, 7 }, { 4, 5, 6, 7 } }; for (int q = 0; q < 4; q++) { float a = (I[j][q] + .5f) * (float)M_PI / 4, u = cosf(a) * r, v = sinf(a) * r; p[q][0] = x + (face == 0 || face == 3 ? u : 0); p[q][1] = y + (face == 3 ? 0 : v); p[q][2] = z + (face == 1 ? -u : face == 2 ? u : face == 3 ? -v : 0); } quad((const float (*)[3])p, T_W, c, 1, 1); }
}
static void skull(float x, float y, float z, float s, col c)
{
    tbox(x, y + .3f * s, z, .92f * s, .62f * s, .86f * s, .72f * s, .66f * s, T_W, T_W, c, mulc(c, 1.05f), 0); tbox(x, y, z + .08f * s, .58f * s, .34f * s, .6f * s, .66f * s, .66f * s, T_W, T_W, mulc(c, .92f), c, NT | NB);
    for (int k = 0; k < 2; k++) fq(x + (k ? .21f : -.21f) * s, y + .4f * s, .24f * s, .24f * s, z + .45f * s, rgb(0x2a1f3c)); fq(x, y + .1f * s, .4f * s, .07f * s, z + .425f * s, rgb(0x4a3f58));
}

/* ---- who walks about ---- */
#define BONE rgb(0xf7f0dc)
static void m_bones(void)
{
    for (int k = 0; k < 2; k++) { float s = k ? .13f : -.13f; limb(1 + k); tbox(s, 0, 0, .13f, .55f, .16f, .13f, .13f, T_W, T_W, BONE, BONE, NT); limb(3 + k); tbox(s * 2.7f, .5f, 0, .11f, .62f, .12f, .12f, .12f, T_W, T_W, BONE, BONE, 0); } limb(0);
    tbox(0, .5f, 0, .4f, .12f, .24f, .4f, .24f, T_W, T_W, BONE, BONE, 0); box(0, .6f, 0, .13f, .5f, .13f, mulc(BONE, .8f)); tbox(0, .74f, 0, .46f, .13f, .32f, .46f, .3f, T_W, T_W, BONE, BONE, 0); tbox(0, .96f, 0, .54f, .13f, .34f, .5f, .3f, T_W, T_W, BONE, BONE, 0); skull(0, 1.14f, .02f, .5f, BONE);
}
static void m_boneman(void)                             /* taller than the houses */
{
    for (int k = 0; k < 2; k++) {
        float s = k ? 1 : -1; limb(1 + k); tbox(s * .85f, 0, .35f, .8f, .45f, 1.6f, .55f, .9f, T_W, T_W, BONE, BONE, NB); rod(3, s * .85f, .3f, 0, .32f, s * .7f, 3.9f, 0, .36f, BONE);
        limb(3 + k); rod(3, s * 1.75f, 7.1f, 0, .34f, s * 2.1f, 5.2f, 0, .28f, BONE); rod(3, s * 2.1f, 5.2f, 0, .34f, s * 2.f, 3.4f, .5f, .26f, BONE); tbox(s * 2.f, 2.8f, .55f, .6f, .75f, .5f, .5f, .4f, T_W, T_W, BONE, BONE, NT | NB); } limb(0);
    tbox(0, 3.7f, 0, 1.7f, .75f, 1.1f, 2.1f, 1.2f, T_W, T_W, BONE, BONE, NB); fq(0, 4.4f, .5f, 3.2f, .1f, mulc(BONE, .7f));
    for (int k = 0; k < 3; k++) { float w = 2.1f + k * .42f, y = 5.f + k * .82f; tbox(0, y, .06f, w, .4f, 1.35f, w * 1.04f, 1.3f, T_W, T_W, BONE, mulc(BONE, .86f), 0); } skull(0, 7.75f, .2f, 2.3f, BONE);
}
static void m_ghost(void) { col w = rgb(0xf0f6ff); prism(7, 0, .12f, 0, .5f, .36f, .75f, T_W, mulc(w, .92f), (col){ 0 }); prism(7, 0, .87f, 0, .36f, .12f, .36f, T_W, w, w); for (int k = 0; k < 2; k++) { fq(k ? .13f : -.13f, .82f, .13f, .2f, .4f, rgb(0x2a2148)); tbox(k ? .42f : -.42f, .55f, .14f, .2f, .16f, .3f, .14f, .2f, T_W, T_W, w, w, 0); } fq(0, .62f, .12f, .1f, .43f, rgb(0x2a2148)); }
static void m_penguin(void)
{
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(1 + k); tbox(s * .14f, 0, .1f, .2f, .12f, .36f, .16f, .26f, T_W, T_W, rgb(0xffa02e), rgb(0xffb95c), 0); limb(3 + k); tbox(s * .34f, .32f, 0, .08f, .46f, .24f, .08f, .2f, T_W, T_W, rgb(0x2b3350), rgb(0x2b3350), 0); } limb(0);
    tbox(0, .1f, 0, .56f, .78f, .46f, .42f, .34f, T_W, T_W, rgb(0x2f3858), rgb(0x2f3858), NF); quad((const float[4][3]){ { -.28f, .1f, .23f }, { .28f, .1f, .23f }, { .21f, .88f, .17f }, { -.21f, .88f, .17f } }, T_W, rgb(0xffffff), .92f, 1);
    tbox(0, .86f, 0, .42f, .34f, .38f, .34f, .3f, T_W, T_W, rgb(0x2f3858), rgb(0x3a456c), 0); tbox(0, .92f, .24f, .18f, .11f, .24f, .1f, .16f, T_W, T_W, rgb(0xffa02e), rgb(0xffb95c), NB); for (int k = 0; k < 2; k++) fq(k ? .1f : -.1f, 1.04f, .08f, .08f, .2f, WH);
}
static void rex(float s, int small)                     /* the big one and the little ones */
{
    col g = small ? rgb(0xd98a3c) : rgb(0x6fb04a), d = mulc(g, .8f), y = rgb(0xf0e6b0);
    for (int k = 0; k < 2; k++) { float q = (k ? .62f : -.62f) * s; limb(1 + k); tbox(q, 0, .3f * s, .6f * s, .3f * s, 1.2f * s, .5f * s, .8f * s, T_W, T_W, d, d, NB); tbox(q, .28f * s, -.05f * s, .4f * s, 2.3f * s, .5f * s, .66f * s, 1.2f * s, T_W, T_W, g, g, NT); limb(3 + k); if (!small) tbox(q * .95f, 2.05f * s, 1.55f * s, .2f * s, .6f * s, .24f * s, .24f * s, .3f * s, T_W, T_W, d, d, NB); } limb(0);
    part(2.3f * s, -1.1f * s, 1.15f * s, 1.3f * s, 2.75f * s, 1.25f * s, 1.2f * s, 1.5f * s, g, 2); part(1.75f * s, -3.3f * s, .34f * s, .4f * s, 2.3f * s, -1.1f * s, 1.15f * s, 1.3f * s, g, 0); part(2.1f * s, -4.9f * s, .06f * s, .06f * s, 1.75f * s, -3.3f * s, .34f * s, .4f * s, d, 0);
    part(3.f * s, 1.1f * s, .9f * s, 1.1f * s, 4.1f * s, 1.7f * s, .84f * s, .9f * s, g, 0);
    part(4.2f * s, 1.3f * s, 1.f * s, .95f * s, 4.1f * s, 3.2f * s, .72f * s, .6f * s, g, 3); part(3.66f * s, 1.5f * s, .7f * s, .24f * s, 3.5f * s, 3.05f * s, .6f * s, .22f * s, d, 2);
    if (!small) { for (int k = 0; k < 2; k++) for (int q = 0; q < 3; q++) { float X = (k ? .37f : -.37f) * s, Z = (3.05f - q * .5f) * s, v[4][3] = { { X, 3.6f * s, Z }, { X + (k ? .02f : -.02f) * s, 3.85f * s, Z + (k ? .16f : -.16f) * s }, { X + (k ? .02f : -.02f) * s, 3.85f * s, Z - (k ? .16f : -.16f) * s }, { X + (k ? .02f : -.02f) * s, 3.85f * s, Z - (k ? .16f : -.16f) * s } }; quad((const float (*)[3])v, T_W, y, 1, 1); } fq(0, 3.68f * s, .56f * s, .14f * s, 3.215f * s, y); }
    for (int k = 0; k < 2; k++) { tbox((k ? .42f : -.42f) * s, 4.42f * s, 1.95f * s, .2f * s, .26f * s, .3f * s, .2f * s, .3f * s, T_W, T_W, rgb(0xffe14d), rgb(0xffe14d), NB); fq((k ? .42f : -.42f) * s, 4.45f * s, .12f * s, .18f * s, 2.12f * s, rgb(0x2a1f3c)); }
}
static void m_raptor(void) { rex(.28f, 1); }
static void m_rex(void) { rex(1.24f, 0); }
static void m_longneck(void)
{
    col g = rgb(0x5f9fc4), d = mulc(g, .8f);
    for (int k = 0; k < 4; k++) { float x = k & 1 ? .95f : -.95f, z = k & 2 ? 1.5f : -1.5f; limb((k == 0 || k == 3) ? 1 : 2); tbox(x, 0, z, .95f, 2.9f, 1.05f, .85f, 1.f, T_W, T_W, d, d, NT); } limb(0);
    part(3.5f, -2.5f, 2.f, 1.9f, 3.7f, 2.3f, 2.2f, 2.1f, g, 3); part(2.6f, -5.4f, .7f, .7f, 3.5f, -2.5f, 2.f, 1.9f, g, 0); part(2.1f, -8.2f, .1f, .1f, 2.6f, -5.4f, .7f, .7f, d, 0);
    part(4.f, 1.9f, 1.4f, 1.5f, 6.2f, 3.5f, .95f, 1.1f, g, 0); part(6.f, 3.2f, .95f, 1.2f, 9.2f, 4.3f, .72f, .9f, g, 0); part(9.4f, 3.7f, .95f, .95f, 9.2f, 5.6f, .7f, .6f, g, 3);
    for (int k = 0; k < 2; k++) { tbox(k ? .42f : -.42f, 9.55f, 4.5f, .16f, .3f, .3f, .16f, .3f, T_W, T_W, WH, WH, NB); fq(k ? .42f : -.42f, 9.6f, .12f, .2f, 4.67f, rgb(0x2a1f3c)); } for (int k = 0; k < 3; k++) tbox(0, 4.5f + k * .1f, -1.6f + k * 1.5f, .9f, .16f, .7f, .9f, .7f, T_W, T_W, rgb(0x8fd0e8), rgb(0x8fd0e8), NF | NB | NL | NR);
}
static void m_elephant(void)
{
    col g = rgb(0xa9aec4), d = mulc(g, .84f);
    for (int k = 0; k < 4; k++) { float x = k & 1 ? .72f : -.72f, z = k & 2 ? .95f : -1.05f; limb((k == 0 || k == 3) ? 1 : 2); tbox(x, 0, z, .74f, 1.5f, .8f, .7f, .76f, T_W, T_W, d, d, NT); } limb(0);
    part(2.3f, -1.75f, 1.75f, 1.75f, 2.4f, 1.3f, 1.9f, 1.95f, g, 3); part(3.f, 1.1f, 1.35f, 1.4f, 2.95f, 2.4f, 1.1f, 1.15f, g, 2);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; tbox(s * 1.15f, 2.3f, 1.35f, .9f, 1.4f, .16f, 1.15f, .16f, T_W, T_W, mulc(g, 1.06f), g, 0); rod(3, s * .4f, 2.5f, 2.35f, .13f, s * .5f, 2.f, 3.2f, .04f, BONE); fq(s * .36f, 3.1f, .16f, .2f, 2.42f, rgb(0x2a1f3c)); }
    rod(4, 0, 2.75f, 2.35f, .34f, 0, 1.5f, 2.95f, .26f, g); rod(4, 0, 1.5f, 2.95f, .26f, 0, .7f, 3.4f, .16f, d); tinted(1); tbox(0, 2.f, -.3f, 1.98f, 1.36f, 1.7f, 1.74f, 1.6f, T_W, T_W, WH, WH, NF | NB); tbox(0, 3.36f, -.3f, 1.1f, .5f, 1.f, .8f, .8f, T_STRIPE, T_W, WH, WH, 0); tinted(0);
}
static void m_robot(void)
{
    col s = rgb(0xb4bfd6), d = rgb(0x5a6484);
    for (int k = 0; k < 2; k++) { float q = k ? 1 : -1; limb(1 + k); tbox(q * .95f, 0, .2f, 1.2f, .7f, 2.f, 1.f, 1.5f, T_W, T_W, d, d, NB); tbox(q * .95f, .6f, 0, .7f, 2.7f, .8f, .8f, .9f, T_W, T_W, s, s, NT); limb(3 + k); tbox(q * 2.35f, 3.3f, 0, .7f, 2.9f, .8f, .8f, .9f, T_W, T_W, s, s, k ? NL : NR); tbox(q * 2.35f, 2.4f, .1f, 1.05f, .95f, 1.1f, 1.f, 1.f, T_W, T_W, d, d, k ? NL : NR); } limb(0);
    tbox(0, 3.2f, 0, 2.2f, .8f, 1.5f, 2.6f, 1.7f, T_W, T_W, d, d, NT); tinted(1); tbox(0, 4.f, 0, 3.f, 2.6f, 2.f, 3.6f, 2.2f, T_W, T_W, WH, WH, 0); tinted(0);
    fq(0, 4.6f, 1.7f, 1.2f, 1.1f, rgb(0x26304e)); for (int k = 0; k < 3; k++) fq(-.5f + k * .5f, 4.85f, .32f, .6f - .16f * k, 1.14f, rgb(k == 0 ? 0xff5a5f : k == 1 ? 0xffd23c : 0x6fe88a));
    tbox(0, 6.7f, .1f, 1.9f, 1.5f, 1.7f, 1.7f, 1.5f, T_W, T_W, s, rgb(0xd5ddec), 0); fq(0, 7.2f, 1.5f, .5f, .98f, rgb(0x7dfff0)); rod(3, 0, 8.2f, 0, .12f, 0, 9.1f, 0, .1f, d); tbox(0, 9.f, 0, .46f, .46f, .46f, .4f, .4f, T_W, T_W, rgb(0xff5a5f), rgb(0xff8a90), NB);
}
static void m_snowgiant(void)
{
    col w = rgb(0xeef6ff), b = rgb(0xc4dcf4), h = rgb(0x39426a);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(1 + k); tbox(s * .85f, 0, .2f, 1.3f, 1.7f, 1.7f, 1.2f, 1.3f, T_W, T_W, b, b, NT); limb(3 + k); rod(3, s * 1.5f, 4.9f, 0, .6f, s * 2.6f, 2.1f, .7f, .8f, w); } limb(0);
    prism(5, 0, 1.2f, 0, 1.6f, 2.2f, 1.9f, T_W, mulc(w, .9f), (col){ 0 }); prism(5, 0, 3.1f, 0, 2.2f, 1.3f, 1.9f, T_W, w, (col){ 0 }); prism(5, 0, 5.f, 0, 1.2f, 1.5f, .9f, T_W, mulc(w, .94f), (col){ 0 }); prism(5, 0, 5.9f, 0, 1.5f, 1.f, 1.1f, T_W, w, (col){ 0 });
    tinted(1); tbox(0, 4.6f, .1f, 2.7f, .55f, 2.6f, 2.5f, 2.5f, T_W, T_W, WH, WH, NT); tinted(0); tbox(0, 5.7f, 1.4f, .4f, .4f, 1.3f, .1f, .9f, T_W, T_W, rgb(0xff8a2b), rgb(0xffa85c), NB);
    for (int k = 0; k < 2; k++) { fq(k ? .46f : -.46f, 6.1f, .3f, .42f, 1.3f, rgb(0x2a2f4c)); fq(0, 2.7f + k * .8f, .36f, .36f, 1.9f - k * .1f, rgb(0x2a2f4c)); } tbox(0, 6.9f, 0, 2.7f, .22f, 2.7f, 2.7f, 2.7f, T_W, T_W, h, h, 0); tbox(0, 7.1f, 0, 1.6f, 1.1f, 1.6f, 1.5f, 1.5f, T_W, T_W, h, rgb(0x4c5788), 0);
}
static void m_ginger_man(void)
{
    col b = rgb(0xc67c3e), t = rgb(0xdb9552);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(1 + k); tbox(s * .8f, 0, 0, 1.3f, 2.5f, 1.f, 1.2f, .9f, T_W, T_W, b, t, NT); fq(s * .8f, .45f, 1.3f, .3f, .53f, WH); limb(3 + k); tbox(s * 2.f, 2.6f, 0, 1.f, 2.4f, .9f, 1.f, .9f, T_W, T_W, b, t, 0); fq(s * 2.f, 2.9f, 1.f, .3f, .48f, WH); } limb(0);
    tbox(0, 2.3f, 0, 2.7f, 2.8f, 1.1f, 2.9f, 1.f, T_W, T_W, b, t, 0); for (int k = 0; k < 3; k++) { static const unsigned c[3] = { 0xff5a7a, 0x6fd0ff, 0xffd23c }; fq(0, 2.6f + k * .72f, .5f, .5f, .58f, rgb(c[k])); }
    prism(7, 0, 5.f, 0, 1.2f, 1.6f, .8f, T_W, b, (col){ 0 }); prism(7, 0, 5.8f, 0, 1.6f, 1.1f, 1.3f, T_W, b, t); for (int k = 0; k < 2; k++) fq(k ? .5f : -.5f, 6.f, .36f, .44f, 1.5f, WH); quad((const float[4][3]){ { -.5f, 5.35f, 1.4f }, { .5f, 5.35f, 1.4f }, { .75f, 5.65f, 1.5f }, { -.75f, 5.65f, 1.5f } }, T_W, WH, 1, 1);
    tinted(1); tbox(0, 4.75f, .7f, 1.5f, .6f, .4f, 1.5f, .4f, T_W, T_W, WH, WH, NB); tinted(0);
}
static void m_pumpking(void)
{
    col o = rgb(0xf5812a), c = rgb(0x5a4684);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(1 + k); tbox(s * .6f, 0, .25f, .7f, .5f, 1.3f, .6f, .9f, T_W, T_W, rgb(0x2e2440), rgb(0x2e2440), NB); rod(3, s * .6f, .4f, 0, .3f, s * .6f, 2.4f, 0, .3f, rgb(0x7a6038)); limb(3 + k); rod(3, s * 1.2f, 5.f, 0, .5f, s * 2.4f, 3.7f, .5f, .4f, c); rod(3, s * 2.4f, 3.7f, .5f, .24f, s * 2.7f, 2.5f, .9f, .14f, rgb(0x9a7844)); } limb(0);
    tbox(0, 2.f, 0, 3.f, 3.2f, 2.f, 1.9f, 1.3f, T_W, T_W, c, c, 0); quad((const float[4][3]){ { -.36f, 2.f, 1.02f }, { .36f, 2.f, 1.02f }, { .3f, 5.1f, .68f }, { -.3f, 5.1f, .68f } }, T_W, rgb(0xe8c060), 1, 1);
    prism(6, 0, 5.1f, 0, 1.1f, 1.8f, 1.f, T_W, mulc(o, .88f), (col){ 0 }); prism(6, 0, 6.1f, 0, 1.8f, .8f, 1.2f, T_W, o, mulc(o, 1.08f)); rod(3, 0, 7.2f, 0, .26f, .3f, 8.1f, 0, .16f, rgb(0x5f8a3a));
    for (int k = 0; k < 2; k++) f3(k ? .6f : -.6f, 6.1f, .66f, .55f, 1.62f, rgb(0xffe45c)); quad((const float[4][3]){ { -.5f, 5.3f, 1.42f }, { .5f, 5.3f, 1.42f }, { .95f, 5.85f, 1.66f }, { -.95f, 5.85f, 1.66f } }, T_W, rgb(0xffcf3a), 1, 1); fq(-.3f, 5.6f, .26f, .27f, 1.68f, o); fq(.3f, 5.3f, .26f, .27f, 1.58f, o);
}
static void m_cactusman(void)
{
    col g = rgb(0x4fa868), h = rgb(0x6fc284);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(1 + k); tbox(s * .65f, 0, .2f, 1.f, 1.5f, 1.3f, .9f, 1.f, T_W, T_W, rgb(0x8a5a34), rgb(0x8a5a34), NT); limb(3 + k); tbox(s * 1.8f, 3.2f, 0, 1.2f, .7f, .8f, 1.2f, .8f, T_W, T_W, g, h, k ? NL : NR); tbox(s * 2.2f, 3.6f, 0, .7f, 1.5f, .8f, .5f, .5f, T_W, T_W, g, h, 0); } limb(0);
    prism(6, 0, 1.4f, 0, 1.3f, 1.35f, 4.8f, T_W, g, (col){ 0 }); prism(6, 0, 6.1f, 0, 2.3f, 2.1f, .25f, T_W, rgb(0xe0b060), rgb(0xf0c878)); tinted(1); prism(6, 0, 6.3f, 0, 1.1f, .8f, 1.1f, T_W, WH, WH); tinted(0);
    for (int k = 0; k < 2; k++) { fq(k ? .42f : -.42f, 5.f, .3f, .42f, 1.3f, rgb(0x22342c)); quad((const float[4][3]){ { k ? 0 : -1.f, k ? 4.55f : 4.15f, 1.34f }, { k ? 1.f : 0, k ? 4.15f : 4.55f, 1.34f }, { k ? .8f : 0, k ? 4.5f : 4.85f, 1.34f }, { k ? 0 : -.8f, k ? 4.85f : 4.5f, 1.34f } }, T_W, rgb(0x6b4226), 1, 1); }
}
static void m_crab(void)
{
    col r = rgb(0xff5e4a), d = mulc(r, .82f);
    for (int k = 0; k < 6; k++) { float s = k & 1 ? 1 : -1, z = (float)(k / 2 - 1) * 1.3f; limb((k + k / 2) % 2 ? 1 : 2); rod(3, s * 2.2f, 2.4f, z, .36f, s * 4.4f, 0, z * 1.7f, .12f, d); } limb(0);
    prism(6, 0, 1.2f, 0, 2.3f, 3.1f, .9f, T_W, rgb(0xffc49a), (col){ 0 }); prism(6, 0, 2.1f, 0, 3.1f, 1.7f, 1.2f, T_W, r, mulc(r, 1.08f));
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; limb(3 + k); rod(3, s * 2.f, 2.f, 1.6f, .4f, s * 2.9f, 2.4f, 3.1f, .44f, r); tbox(s * 2.8f, 1.9f, 3.7f, 1.6f, 1.2f, 1.7f, 1.2f, 1.4f, T_W, T_W, r, mulc(r, 1.1f), 0); for (int q = 0; q < 2; q++) { float x = s * 2.8f + (q ? .5f : -.5f); quad((const float[4][3]){ { x + (q ? -.05f : .05f), 2.5f, 5.7f }, { x + .3f, 2.7f, 4.4f }, { x - .3f, 2.7f, 4.4f }, { x - .3f, 2.7f, 4.4f } }, T_W, mulc(r, 1.1f), 1, 1); }
        limb(0); tbox(s * .8f, 2.9f, 1.4f, .4f, 1.6f, .4f, .8f, .7f, T_W, T_W, WH, WH, NB); fq(s * .8f, 3.9f, .34f, .44f, 1.78f, rgb(0x2a1f3c)); }
}
static void m_duck(void)                                /* a bath duck that has seen the world */
{
    col y = rgb(0xffd42e), o = rgb(0xff8a2b);
    for (int k = 0; k < 2; k++) { float s = k ? .85f : -.85f; limb(1 + k); tbox(s, 0, .4f, 1.1f, .25f, 1.6f, .7f, 1.f, T_W, T_W, o, o, NB); rod(3, s, .2f, 0, .22f, s, 1.5f, 0, .22f, o); } limb(0);
    part(2.1f, -2.6f, 1.3f, .9f, 2.2f, -.8f, 3.2f, 2.f, y, 1); part(2.2f, -.8f, 3.2f, 2.f, 2.5f, 1.8f, 2.4f, 2.1f, y, 2); part(3.f, -3.6f, .5f, .3f, 2.3f, -2.4f, 1.2f, .8f, y, 1);
    for (int k = 0; k < 2; k++) { limb(3 + k); tbox(k ? 1.62f : -1.62f, 1.7f, -.4f, .3f, 1.2f, 2.f, .24f, 2.4f, T_W, T_W, mulc(y, .9f), y, k ? NL : NR); } limb(0);
    prism(6, 0, 3.2f, .9f, .9f, 1.5f, 1.4f, T_W, mulc(y, .94f), (col){ 0 }); prism(6, 0, 4.6f, .9f, 1.5f, .8f, 1.2f, T_W, y, y); tbox(0, 3.9f, 2.5f, 1.3f, .45f, 1.2f, .9f, .9f, T_W, T_W, o, rgb(0xffa85c), NB); tinted(1); tbox(0, 4.65f, 2.1f, 2.1f, .55f, .4f, 2.2f, .4f, T_W, T_W, rgb(0x5a5a70), rgb(0x8a8aa0), NB); tinted(0); for (int k = 0; k < 2; k++) fq(k ? .52f : -.52f, 4.7f, .8f, .46f, 2.34f, rgb(0x1d1838));
}

/* ---- Bonewood ---- */
static void m_deadtree(void) { col c = rgb(0x6a5662); rod(5, 0, 0, 0, .34f, .1f, 1.9f, 0, .2f, c); rod(4, .1f, 1.8f, 0, .2f, -.1f, 3.6f, .1f, .08f, c); static const float B[5][5] = { { 1.4f, 1.3f, 2.7f, .4f, .12f }, { 1.6f, -1.3f, 2.9f, .3f, .12f }, { 2.f, .5f, 3.5f, -1.f, .1f }, { 2.4f, .9f, 3.9f, .6f, .09f }, { 2.5f, -.9f, 4.1f, -.3f, .09f } }; for (int k = 0; k < 5; k++) rod(3, .05f, B[k][0], 0, B[k][4], B[k][1], B[k][2], B[k][3], .03f, c); rod(3, 1.f, 2.45f, .3f, .07f, 1.9f, 2.6f, -.2f, .02f, c); }
static void m_grave(void) { col s = rgb(0xb4bac8); box(0, 0, 0, 1.05f, .18f, .55f, mulc(s, .84f)); tbox(0, .18f, 0, .82f, .75f, .26f, .82f, .26f, T_W, T_W, s, s, NT); tbox(0, .93f, 0, .82f, .26f, .26f, .44f, .24f, T_W, T_W, s, mulc(s, 1.08f), 0); fq(0, .42f, .1f, .52f, .14f, rgb(0x6a7288)); fq(0, .68f, .34f, .1f, .145f, rgb(0x6a7288)); }
static void m_pumpkin(void) { col o = rgb(0xf5812a); prism(7, 0, 0, 0, .36f, .6f, .32f, T_W, mulc(o, .86f), (col){ 0 }); prism(7, 0, .32f, 0, .6f, .52f, .32f, T_W, o, (col){ 0 }); prism(7, 0, .64f, 0, .52f, .16f, .16f, T_W, mulc(o, 1.08f), o); tbox(.03f, .76f, 0, .16f, .26f, .16f, .1f, .1f, T_W, T_W, rgb(0x5f8a3a), rgb(0x7fae4a), 0); for (int k = 0; k < 2; k++) f3(k ? .2f : -.2f, .4f, .2f, .18f, .58f, rgb(0xffe45c)); fq(0, .2f, .46f, .12f, .57f, rgb(0xffcf3a)); }
static void m_crypt(void)
{
    col s = rgb(0xaab0c0), d = rgb(0x868c9e); tbox(0, 0, 0, 6.4f, .5f, 6.8f, 6.f, 6.4f, T_W, T_W, d, d, 0); tbox(0, .5f, -.4f, 4.8f, 3.f, 5.f, 4.8f, 5.f, T_TILE, T_W, s, s, NT); gable(0, 3.5f, .1f, 4.6f, 5.6f, 1.8f, T_TILE, rgb(0x5f6884), s);
    for (int k = 0; k < 2; k++) { float x = k ? 1.9f : -1.9f; prism(6, x, .5f, 2.5f, .34f, .28f, 3.f, T_W, WH, (col){ 0 }); box(k ? 2.4f : -2.4f, .5f, 2.9f, .5f, .9f, .5f, rgb(0x5a6078)); box(k ? 2.4f : -2.4f, 1.4f, 2.9f, .4f, .4f, .4f, rgb(0x9affc0)); } fq(0, .5f, 1.8f, 2.4f, 2.13f, rgb(0x1c1830)); skull(0, 3.f, 2.3f, .9f, BONE);
}
static void m_haunted(void)
{
    tinted(1); tbox(-.7f, 0, 0, 7.f, 4.6f, 6.f, 7.f, 6.f, T_HOUSE, T_W, rgb(0xb0a4c4), WH, NT); tbox(3.2f, 0, 1.4f, 3.2f, 7.8f, 3.2f, 2.9f, 2.9f, T_ARCH, T_W, rgb(0xa294bc), WH, NT); tinted(0);
    gable(-.7f, 4.5f, 0, 7.f, 6.f, 3.4f, T_TILE, rgb(0x5a4a7c), rgb(0x8a7ca4)); tbox(3.2f, 7.8f, 1.4f, 4.f, 3.8f, 4.f, .1f, .1f, T_TILE, T_W, rgb(0x6a4f94), WH, NT); tbox(-3.f, 5.4f, -1.2f, .9f, 2.6f, .9f, 1.1f, 1.1f, T_TILE, T_W, rgb(0x7a7090), rgb(0x3a3048), 0);
    fq(3.2f, 5.4f, 1.1f, 1.4f, 3.03f, rgb(0xffd84a)); tbox(-.7f, 2.9f, 3.5f, 4.6f, .24f, 1.4f, 4.6f, 1.2f, T_W, T_W, rgb(0x4a3d68), rgb(0x6a5c8c), NB); for (int k = 0; k < 2; k++) box(k ? 1.3f : -2.7f, 0, 4.f, .22f, 2.9f, .22f, rgb(0x4a3d68)); fq(-.7f, 5.4f, 1.f, 1.f, 2.4f, rgb(0xffd84a));
}

/* ---- Dino Valley ---- */
static void frond(float a, float r, float y, float w, col c) { float x = cosf(a), z = sinf(a); quad((const float[4][3]){ { -z * w + x * r * .5f, y, x * w + z * r * .5f }, { z * w + x * r * .5f, y, -x * w + z * r * .5f }, { 0, .12f, 0 }, { 0, .12f, 0 } }, T_W, c, 1.06f, .8f); quad((const float[4][3]){ { x * r, y * .6f, z * r }, { z * w + x * r * .5f, y, -x * w + z * r * .5f }, { -z * w + x * r * .5f, y, x * w + z * r * .5f }, { -z * w + x * r * .5f, y, x * w + z * r * .5f } }, T_W, c, 1, 1.06f); }
static void m_fern(void) { for (int k = 0; k < 8; k++) frond((float)k * .785f + .2f, k & 1 ? .8f : 1.f, k & 1 ? .85f : .6f, .24f, rgb(k & 1 ? 0x7fd65a : 0x4fae4a)); }
static void m_egg(void) { prism(7, 0, 0, 0, .8f, .66f, .22f, T_CRATE, rgb(0xc89a5a), rgb(0x9a7040)); tinted(1); prism(7, 0, .14f, 0, .34f, .5f, .32f, T_W, mulc(WH, .88f), (col){ 0 }); prism(7, 0, .46f, 0, .5f, .4f, .4f, T_W, WH, (col){ 0 }); prism(7, 0, .86f, 0, .4f, .1f, .34f, T_W, WH, WH); tinted(0); for (int k = 0; k < 3; k++) fq(-.18f + k * .17f, .36f + (k & 1) * .3f, .13f, .14f, .5f - (k & 1) * .02f, rgb(0x6a8ac8)); }
static void m_hut(void)
{
    prism(8, 0, 0, 0, 2.8f, 2.7f, .4f, T_CRATE, rgb(0xb0804c), (col){ 0 }); prism(8, 0, .4f, 0, 2.6f, 2.5f, 2.3f, T_CRATE, rgb(0xd9ae68), (col){ 0 }); prism(8, 0, 2.6f, 0, 3.7f, 1.7f, 1.8f, T_TILE, rgb(0xe8c25c), (col){ 0 }); prism(8, 0, 4.2f, 0, 2.f, .1f, 1.6f, T_TILE, rgb(0xf0d070), (col){ 0 }); fq(0, .4f, 1.3f, 1.8f, 2.45f, rgb(0x4a3020)); skull(0, 2.4f, 2.8f, .7f, BONE);
}
static void m_temple(void)
{
    col s = rgb(0xc9bf98), d = rgb(0xa89e78); for (int k = 0; k < 4; k++) tbox(0, k * 2.4f, 0, 13.6f - k * 2.8f, 2.4f, 13.6f - k * 2.8f, 12.6f - k * 2.8f, 12.6f - k * 2.8f, T_TILE, T_W, k & 1 ? d : s, rgb(0x9fc06a), 0);
    quad((const float[4][3]){ { -1.7f, 0, 7.6f }, { 1.7f, 0, 7.6f }, { 1.5f, 9.6f, 2.6f }, { -1.5f, 9.6f, 2.6f } }, T_STRIPE, rgb(0xe8deb8), 1, 1); tbox(0, 9.6f, 0, 3.6f, 2.6f, 3.6f, 3.6f, 3.6f, T_W, T_W, s, s, NT); tbox(0, 12.2f, 0, 4.6f, .9f, 4.6f, 3.8f, 3.8f, T_TILE, T_W, d, rgb(0x9fc06a), 0); fq(0, 9.6f, 1.6f, 2.f, 1.85f, rgb(0x2a2030)); for (int k = 0; k < 2; k++) box(k ? 2.4f : -2.4f, 0, 7.2f, 1.f, 1.6f, 1.f, rgb(0xff9a3c));
}
static void m_camp(void) { tinted(1); quad((const float[4][3]){ { 1.7f, 0, 1.6f }, { 1.7f, 0, -1.6f }, { 0, 2.2f, -1.5f }, { 0, 2.2f, 1.5f } }, T_W, WH, .84f, 1); quad((const float[4][3]){ { -1.7f, 0, -1.6f }, { -1.7f, 0, 1.6f }, { 0, 2.2f, 1.5f }, { 0, 2.2f, -1.5f } }, T_W, WH, .84f, 1); f3(0, 0, 3.4f, 2.2f, 1.55f, mulc(WH, .92f)); quad((const float[4][3]){ { 1.7f, 0, -1.6f }, { -1.7f, 0, -1.6f }, { 0, 2.2f, -1.5f }, { 0, 2.2f, -1.5f } }, T_W, WH, .84f, 1); tinted(0); f3(0, 0, 1.3f, 1.6f, 1.6f, rgb(0x3a2c44)); box(0, 0, 1.52f, .1f, 2.4f, .1f, rgb(0x8a6a4c)); }

/* ---- Whirligig Park ---- */
static void m_carousel(void)
{
    int n = 8; prism(8, 0, 0, 0, 5.f, 4.8f, .6f, T_W, rgb(0xff6fa8), rgb(0xfff0d0)); prism(4, 0, .6f, 0, 1.3f, 1.3f, 3.8f, T_STRIPE, WH, (col){ 0 });
    for (int k = 0; k < n; k++) { float a = k * 2 * (float)M_PI / n, b = a + 2 * (float)M_PI / n, r = 5.4f; tinted(k & 1); quad((const float[4][3]){ { cosf(b) * r, 4.3f, sinf(b) * r }, { cosf(a) * r, 4.3f, sinf(a) * r }, { cosf(a) * .3f, 7.4f, sinf(a) * .3f }, { cosf(b) * .3f, 7.4f, sinf(b) * .3f } }, T_W, WH, .92f, 1); quad((const float[4][3]){ { cosf(b) * r, 3.7f, sinf(b) * r }, { cosf(a) * r, 3.7f, sinf(a) * r }, { cosf(a) * r, 4.3f, sinf(a) * r }, { cosf(b) * r, 4.3f, sinf(b) * r } }, T_W, k & 1 ? WH : rgb(0xffd23c), 1, 1); } tinted(0);
    for (int k = 0; k < 4; k++) { static const unsigned c[4] = { 0xffffff, 0x8fd8ff, 0xffd08a, 0xd8b0ff }; float a = k * .8f + .35f, x = cosf(a) * 3.8f, z = sinf(a) * 3.8f, y = 1.2f + (k & 1) * .5f; col q = rgb(c[k]); tbox(x, y, z, 1.5f, .8f, .6f, 1.4f, .5f, T_W, T_W, q, q, NB); quad((const float[4][3]){ { x + .4f, y + .7f, z + .26f }, { x + .9f, y + .7f, z + .26f }, { x + 1.1f, y + 1.5f, z + .26f }, { x + .5f, y + 1.6f, z + .26f } }, T_W, q, 1, 1); fq(x, .6f, .12f, 3.4f, z + .34f, rgb(0xffb62e)); }
}
static void m_helter(void)                              /* a slide wound round a tower */
{
    prism(8, 0, 0, 0, 2.7f, 1.4f, 9.f, T_STRIPE, rgb(0xffe680), (col){ 0 }); prism(6, 0, 9.f, 0, 1.8f, 1.8f, .4f, T_W, rgb(0x3bb4ff), (col){ 0 }); prism(5, 0, 9.4f, 0, 1.2f, 1.2f, 1.4f, T_W, rgb(0xfff4d8), (col){ 0 }); prism(7, 0, 10.7f, 0, 1.9f, .1f, 1.9f, T_W, rgb(0xff4f58), (col){ 0 });
    for (int k = 0; k < 13; k++) { float a = 1.2f + k * .8f, b = a + .8f, ya = .3f + k * .64f, yb = ya + .64f, ra = 2.62f - ya * .144f, rb = 2.62f - yb * .144f, w = 1.05f; quad((const float[4][3]){ { cosf(a) * ra, ya, sinf(a) * ra }, { cosf(b) * rb, yb, sinf(b) * rb }, { cosf(b) * (rb + w), yb + .1f, sinf(b) * (rb + w) }, { cosf(a) * (ra + w), ya + .1f, sinf(a) * (ra + w) } }, T_W, rgb(k & 1 ? 0x3b9bff : 0x5fb4ff), 1, 1); quad((const float[4][3]){ { cosf(b) * (rb + w), yb - .3f, sinf(b) * (rb + w) }, { cosf(a) * (ra + w), ya - .3f, sinf(a) * (ra + w) }, { cosf(a) * (ra + w), ya + .4f, sinf(a) * (ra + w) }, { cosf(b) * (rb + w), yb + .4f, sinf(b) * (rb + w) } }, T_W, rgb(0xffb62e), .9f, 1); }
}
static void m_popcorn(void) { tbox(0, .5f, 0, 1.6f, .8f, 1.f, 1.7f, 1.1f, T_STRIPE, T_W, WH, WH, 0); for (int k = 0; k < 2; k++) prism(6, k ? .55f : -.55f, 0, .3f, .34f, .34f, .5f, T_W, rgb(0x4a4460), rgb(0x4a4460)); tbox(0, 1.3f, 0, 1.4f, .9f, .9f, 1.4f, .9f, T_CARGL, T_W, rgb(0xfff2c8), WH, NT); tbox(0, 1.35f, 0, 1.3f, .5f, .96f, 1.1f, .96f, T_W, T_W, rgb(0xffe27a), rgb(0xfff4c0), NL | NR | NT); tbox(0, 2.2f, 0, 1.9f, .5f, 1.4f, 1.f, .7f, T_STRIPE, T_W, WH, rgb(0xff4f58), 0); }
static void m_bigtop(void)
{
    int n = 12; for (int k = 0; k < n; k++) {
        static const float R[5] = { 10.4f, 10.2f, 11.f, 5.2f, .5f }, Y[5] = { 0, 4.6f, 4.8f, 9.f, 14.4f }; float a = (k + .5f) * 2 * (float)M_PI / n, b = a + 2 * (float)M_PI / n;
        for (int j = 0; j < 4; j++) { if (j == 1) continue; quad((const float[4][3]){ { cosf(b) * R[j], Y[j], sinf(b) * R[j] }, { cosf(a) * R[j], Y[j], sinf(a) * R[j] }, { cosf(a) * R[j + 1], Y[j + 1], sinf(a) * R[j + 1] }, { cosf(b) * R[j + 1], Y[j + 1], sinf(b) * R[j + 1] } }, T_W, k & 1 ? rgb(0xfff6e4) : rgb(j ? 0xff4458 : 0xf03a50), .9f, 1); } }
    rod(3, 0, 14.f, 0, .2f, 0, 18.f, 0, .12f, rgb(0xffd23c)); quad((const float[4][3]){ { .1f, 16.4f, 0 }, { 3.2f, 17.f, .4f }, { .1f, 17.8f, 0 }, { .1f, 17.8f, 0 } }, T_W, rgb(0x3bb4ff), 1, 1); quad((const float[4][3]){ { 3.2f, 17.f, .4f }, { .1f, 16.4f, 0 }, { .1f, 17.8f, 0 }, { .1f, 17.8f, 0 } }, T_W, rgb(0x3bb4ff), 1, 1);
    tbox(0, 0, 10.f, 6.f, 4.8f, 2.4f, 5.4f, 2.4f, T_W, T_W, rgb(0xffc93c), rgb(0xffe08a), NB); quad((const float[4][3]){ { -1.7f, 0, 11.25f }, { 1.7f, 0, 11.25f }, { 1.2f, 3.6f, 11.25f }, { -1.2f, 3.6f, 11.25f } }, T_W, rgb(0x3a1f4c), 1, 1); tbox(0, 4.6f, 11.1f, 6.6f, 1.7f, .5f, 5.6f, .5f, T_STARS, T_W, WH, WH, NB); for (int k = 0; k < 2; k++) { tbox(k ? 2.8f : -2.8f, 4.8f, 11.f, .8f, 3.f, .8f, .1f, .1f, T_W, T_W, rgb(0x3bb4ff), WH, NT | NB); }
}

/* ---- what the twists lay about ---- */
static void m_coin(void) { col c = rgb(0xffc21e), h = rgb(0xffe680); int n = 7; float R = .5f, y = .56f, z = .09f; for (int k = 0; k < n; k++) { float a = k * 2 * (float)M_PI / n, b = a + 2 * (float)M_PI / n; quad((const float[4][3]){ { cosf(a) * R, y + sinf(a) * R, z }, { cosf(a) * R, y + sinf(a) * R, -z }, { cosf(b) * R, y + sinf(b) * R, -z }, { cosf(b) * R, y + sinf(b) * R, z } }, T_W, rgb(0xe08a12), 1, 1); if (k && k + 1 < n) for (int s = 0; s < 2; s++) { float q = s ? -z : z, v[4][3] = { { R, y, q }, { cosf(s ? b : a) * R, y + sinf(s ? b : a) * R, q }, { cosf(s ? a : b) * R, y + sinf(s ? a : b) * R, q }, { cosf(s ? a : b) * R, y + sinf(s ? a : b) * R, q } }; quad((const float (*)[3])v, T_W, c, 1, 1.1f); } } fq(0, y - .2f, .16f, .4f, z + .012f, h); }
static void m_chest(void) { col w = rgb(0xb06a34), g = rgb(0xffcf3a); tbox(0, 0, 0, 1.7f, .75f, 1.1f, 1.8f, 1.2f, T_CRATE, T_W, w, w, NT); quad((const float[4][3]){ { -.85f, .78f, .56f }, { .85f, .78f, .56f }, { .85f, .78f, -.56f }, { -.85f, .78f, -.56f } }, T_W, rgb(0xffdf5c), 1, .9f); for (int k = 0; k < 4; k++) box(-.55f + k * .36f, .74f, k & 1 ? .16f : -.1f, .3f, .24f, .3f, rgb(k & 1 ? 0xffee9a : 0xffc21e)); tbox(0, .75f, -.62f, 1.8f, .85f, .5f, 1.8f, .3f, T_CRATE, T_W, w, mulc(w, 1.1f), 0); for (int k = 0; k < 2; k++) tbox(k ? .62f : -.62f, 0, 0, .2f, .78f, 1.18f, .2f, 1.28f, T_W, T_W, g, g, NT | NL | NR); box(0, .4f, .6f, .34f, .36f, .14f, g); }
static void bomb(float s, int big) { col b = rgb(0x39325c); prism(8, 0, 0, 0, .3f * s, .56f * s, .32f * s, T_W, b, (col){ 0 }); prism(8, 0, .32f * s, 0, .56f * s, .5f * s, .34f * s, T_W, big ? rgb(0xff4256) : rgb(0x4a4276), (col){ 0 }); prism(8, 0, .66f * s, 0, .5f * s, .18f * s, .24f * s, T_W, rgb(0x5a5290), rgb(0x8a82b8)); rod(4, 0, .86f * s, 0, .09f * s, .16f * s, 1.16f * s, 0, .07f * s, rgb(0xd9c8a0)); tbox(.2f * s, 1.1f * s, 0, .3f * s, .3f * s, .3f * s, .04f * s, .04f * s, T_W, T_W, rgb(0xff8a2b), rgb(0xffe14d), 0); tbox(.2f * s, 1.2f * s, 0, .14f * s, .3f * s, .14f * s, .04f * s, .04f * s, T_W, T_W, rgb(0xffe98a), WH, 0); for (int k = 0; k < 2; k++) quad((const float[4][3]){ { (k ? .06f : -.26f) * s, .4f * s, .56f * s }, { (k ? .26f : -.06f) * s, .4f * s, .56f * s }, { (k ? .28f : -.08f) * s, (k ? .58f : .5f) * s, .53f * s }, { (k ? .08f : -.28f) * s, (k ? .5f : .58f) * s, .53f * s } }, T_W, WH, 1, 1); }
static void m_bomb(void) { bomb(.95f, 0); }
static void m_bigbomb(void) { bomb(2.5f, 1); }

/* ---- the landmarks: one in each place, and the last thing you can eat ---- */
static void m_clock(void)
{
    col s = rgb(0xf5e8d0), g = rgb(0x4aa88c), y = rgb(0xffc93c); tbox(0, 0, 0, 17.f, 1.4f, 17.f, 15.4f, 15.4f, T_W, T_W, rgb(0xc9c2b4), rgb(0xe3dccd), 0); tbox(0, 1.4f, 0, 11.f, 5.4f, 11.f, 10.f, 10.f, T_ARCH, T_W, rgb(0xf0c9a4), s, 0); tbox(0, 6.8f, 0, 7.2f, 6.6f, 7.2f, 6.8f, 6.8f, T_ARCH, T_W, rgb(0xf7dcc0), s, NT);
    tbox(0, 13.4f, 0, 8.8f, 5.6f, 8.8f, 8.8f, 8.8f, T_W, T_W, s, s, NT); tbox(0, 19.f, 0, 9.8f, .8f, 9.8f, 9.8f, 9.8f, T_W, T_W, y, y, 0); tbox(0, 19.8f, 0, 9.f, 6.4f, 9.f, 1.f, 1.f, T_TILE, T_W, g, g, NT); rod(3, 0, 26, 0, .34f, 0, 29.4f, 0, .06f, y);
    oct(0, 16.2f, 4.42f, 2.5f, 0, y); oct(0, 16.2f, 4.48f, 2.1f, 0, WH); oct(4.45f, 16.2f, 0, 2.2f, 1, WH); oct(-4.45f, 16.2f, 0, 2.2f, 2, WH);
    fq(0, 16.1f, .34f, 1.7f, 4.54f, rgb(0x2a2450)); quad((const float[4][3]){ { -.1f, 16.f, 4.56f }, { 1.3f, 16.5f, 4.56f }, { 1.3f, 16.8f, 4.56f }, { -.1f, 16.4f, 4.56f } }, T_W, rgb(0x2a2450), 1, 1); for (int k = 0; k < 4; k++) prism(4, k & 1 ? 6.4f : -6.4f, 1.4f, k & 2 ? 6.4f : -6.4f, 1.f, .1f, 3.8f, T_W, g, (col){ 0 });
}
static void m_kraken(void)
{
    col p = rgb(0x9a5cd8), q = rgb(0xb87cf0); oct(0, .12f, 0, 11.f, 3, rgb(0x3fa7d8)); prism(6, 0, 0, 0, 4.2f, 5.4f, 4.4f, T_W, mulc(p, .86f), (col){ 0 }); prism(6, 0, 4.4f, 0, 5.4f, 4.9f, 4.6f, T_W, p, (col){ 0 }); prism(6, 0, 9.f, 0, 4.9f, .7f, 4.4f, T_W, q, (col){ 0 });
    for (int k = 0; k < 2; k++) { float x = k ? 2.f : -2.f, z = 5.05f; quad((const float[4][3]){ { x - 1.3f, 4.9f, z }, { x + 1.3f, 4.9f, z }, { x + 1.3f, 7.4f, z - .1f }, { x - 1.3f, 7.4f, z - .1f } }, T_W, rgb(0xfff4c8), 1, 1); fq(x + (k ? -.3f : .3f), 5.1f, 1.f, 1.7f, z + .06f, rgb(0x2a1450)); quad((const float[4][3]){ { x - 1.6f, k ? 6.6f : 7.6f, z + .1f }, { x + 1.6f, k ? 7.6f : 6.6f, z + .1f }, { x + 1.6f, k ? 8.6f : 7.6f, z - .3f }, { x - 1.6f, k ? 7.6f : 8.6f, z - .3f } }, T_W, mulc(p, .66f), 1, 1); }
    for (int k = 0; k < 6; k++) { float a = k * (float)M_PI / 3 + .52f, c = cosf(a), z = sinf(a), h = k & 1 ? 9.6f : 6.8f, t = a + (k & 1 ? .34f : -.34f); col d = k & 1 ? p : q; rod(3, c * 4.6f, .7f, z * 4.6f, 1.5f, c * 8.6f, 2.f, z * 8.6f, 1.3f, d); rod(3, c * 8.4f, 1.7f, z * 8.4f, 1.3f, cosf(t) * 9.2f, h, sinf(t) * 9.2f, .2f, d); }
}
static void m_yeti(void)
{
    col w = rgb(0xf4faff), b = rgb(0xc8dff5), i = rgb(0x8fd4f5); prism(6, 0, 0, 0, 10.8f, 8.8f, 1.8f, T_W, b, w);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; tbox(s * 3.1f, 1.4f, 3.8f, 4.2f, 3.8f, 7.4f, 3.6f, 6.f, T_W, T_W, b, w, NB); rod(4, s * 4.4f, 12.2f, 0, 2.1f, s * 7.4f, 6.4f, 1.8f, 2.f, w); rod(4, s * 7.4f, 6.8f, 1.6f, 2.f, s * 5.2f, 4.6f, 6.4f, 1.7f, w); fq(s * 5.2f, 3.4f, 2.3f, 2.3f, 6.45f, i); rod(3, s * 2.f, 17.2f, .4f, 1.f, s * 4.8f, 21.8f, .8f, .08f, rgb(0xe8d8b8)); }
    tbox(0, 2.f, 0, 9.f, 6.4f, 7.f, 10.6f, 7.4f, T_LEAF, T_W, w, w, NT); tbox(0, 8.4f, 0, 10.6f, 5.f, 7.4f, 6.4f, 5.2f, T_LEAF, T_W, w, w, 0); tbox(0, 13.2f, .8f, 5.4f, 5.4f, 5.2f, 4.2f, 4.f, T_LEAF, T_W, w, w, 0); quad((const float[4][3]){ { -2.1f, 13.6f, 3.6f }, { 2.1f, 13.6f, 3.6f }, { 1.8f, 17.2f, 3.2f }, { -1.8f, 17.2f, 3.2f } }, T_W, i, 1, 1);
    for (int k = 0; k < 2; k++) { fq(k ? .85f : -.85f, 15.6f, .9f, .9f, 3.58f, WH); fq(k ? .78f : -.78f, 15.7f, .4f, .6f, 3.64f, rgb(0x203058)); f3(k ? .8f : -.8f, 14.3f, .6f, .8f, 3.74f, WH); } fq(0, 14.1f, 2.6f, .6f, 3.68f, rgb(0x203058));
}
static void m_mecha(void)
{
    col a = rgb(0x7a6cf0), d = rgb(0x4a4480), n = rgb(0x5ff2ff), m = rgb(0xff4fd8), l = rgb(0xc8c0ff); tbox(0, 0, 0, 20.f, 1.2f, 16.f, 18.6f, 14.6f, T_W, T_W, rgb(0x3a3568), rgb(0x5a4f94), NB);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; int in = k ? NL : NR; tbox(s * 3.4f, 1.2f, .8f, 4.4f, 2.2f, 7.f, 3.6f, 5.f, T_W, T_W, a, a, NB); tbox(s * 3.4f, 3.4f, 0, 2.8f, 5.6f, 3.4f, 3.2f, 3.6f, T_W, T_W, d, d, NT); fq(s * 3.4f, 4.6f, 2.f, 2.8f, 1.9f, l); tbox(s * 7.6f, 13.4f, 0, 5.f, 4.2f, 5.6f, 3.8f, 4.4f, T_W, T_W, a, l, 0); tbox(s * 8.f, 6.6f, .4f, 2.8f, 6.8f, 3.2f, 2.4f, 2.8f, T_W, T_W, d, d, NT | in); tbox(s * 8.f, 4.2f, .6f, 3.8f, 3.2f, 4.f, 3.6f, 3.8f, T_W, T_W, a, l, NB | in); fq(s * 7.6f, 14.6f, 2.6f, .7f, 2.78f, n); }
    tbox(0, 8.6f, 0, 7.6f, 2.f, 4.6f, 6.f, 4.2f, T_W, T_W, a, a, NT | NB); tbox(0, 10.4f, 0, 6.6f, 7.2f, 4.8f, 10.4f, 6.2f, T_W, T_W, a, l, 0); quad((const float[4][3]){ { 0, 12.f, 3.05f }, { 1.7f, 14.f, 3.3f }, { 0, 16.f, 3.35f }, { -1.7f, 14.f, 3.3f } }, T_W, m, 1, 1);
    tbox(0, 17.6f, .2f, 4.f, 3.8f, 4.f, 3.2f, 3.2f, T_W, T_W, d, a, NB); fq(0, 19.f, 3.1f, .9f, 2.3f, n); for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; quad((const float[4][3]){ { s > 0 ? .1f : -2.8f, s > 0 ? 20.6f : 23.8f, 2.f }, { s > 0 ? 2.8f : -.1f, s > 0 ? 23.8f : 20.6f, 2.f }, { s > 0 ? 2.6f : -.1f, s > 0 ? 24.6f : 21.6f, 1.9f }, { s > 0 ? .1f : -2.6f, s > 0 ? 21.6f : 24.6f, 1.9f } }, T_W, rgb(0xffe14d), 1, 1); }
}
static void m_castle(void)
{
    col p = rgb(0xffc4de), w = rgb(0xfff6ea), r = rgb(0xff6fae), b = rgb(0x6fd0ff); tbox(0, 0, 0, 19.f, 1.f, 17.f, 18.f, 16.f, T_W, T_W, rgb(0xffe3a8), w, NB);
    for (int k = 0; k < 4; k++) { float x = k & 1 ? 6.6f : -6.6f, z = k & 2 ? 5.4f : -5.4f; int n = k & 2 ? 6 : 4; prism(n, x, 1, z, 2.3f, 2.f, 8.8f, T_W, k == 1 || k == 2 ? p : w, (col){ 0 }); prism(n, x, 9.8f, z, 2.9f, .1f, 5.f, T_W, k == 1 || k == 2 ? b : r, (col){ 0 }); }
    tbox(0, 1, 5.4f, 9.6f, 5.2f, 1.6f, 9.6f, 1.6f, T_W, T_W, p, w, NL | NR | NB); for (int k = 0; k < 2; k++) quad((const float[4][3]){ { k ? 7.2f : -7.2f, 1, k ? 4.f : -4.f }, { k ? 7.2f : -7.2f, 1, k ? -4.f : 4.f }, { k ? 7.2f : -7.2f, 6.2f, k ? -4.f : 4.f }, { k ? 7.2f : -7.2f, 6.2f, k ? 4.f : -4.f } }, T_W, p, .8f, 1); quad((const float[4][3]){ { -1.6f, 1, 6.28f }, { 1.6f, 1, 6.28f }, { 1.2f, 4.8f, 6.28f }, { -1.2f, 4.8f, 6.28f } }, T_CRATE, rgb(0xa8643c), 1, 1);
    tbox(0, 1, -.6f, 7.f, 12.f, 6.4f, 6.4f, 5.8f, T_ARCH, T_W, w, w, NB); prism(5, 0, 13.f, -.6f, 3.f, 2.7f, 4.6f, T_W, p, (col){ 0 }); prism(5, 0, 17.6f, -.6f, 3.7f, .1f, 6.4f, T_W, r, (col){ 0 });
}
static void m_boneking(void)                            /* on a throne, with a crown on */
{
    col t = rgb(0x7a629f), u = rgb(0x5a4a7c), y = rgb(0xffc93c); tbox(0, 0, 0, 20.f, 2.f, 18.f, 17.f, 15.f, T_W, T_W, u, rgb(0x7a6c94), NB); tbox(0, 2, -.6f, 9.6f, 4.2f, 7.f, 9.4f, 6.8f, T_W, T_W, t, mulc(t, 1.15f), NB | NL | NR); tbox(0, 2, -4.6f, 10.4f, 16.f, 1.8f, 7.6f, 1.2f, T_W, T_W, t, t, 0);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; int in = k ? NL : NR; tbox(s * 5.f, 2, -.6f, 1.8f, 7.f, 7.4f, 1.6f, 7.f, T_W, T_W, u, t, NB | in); rod(3, s * 1.7f, 6.8f, -.8f, .95f, s * 2.f, 7.f, 3.6f, .85f, BONE); rod(3, s * 2.f, 7.2f, 3.4f, .9f, s * 2.f, 2.4f, 4.4f, .6f, BONE); tbox(s * 2.f, 2, 5.2f, 1.6f, .9f, 2.6f, 1.2f, 1.8f, T_W, T_W, BONE, BONE, NB | NL | NR); rod(3, s * 2.8f, 13.2f, -1.4f, .9f, s * 4.8f, 9.4f, 2.6f, .7f, BONE); }
    fq(0, 6, 1.f, 8.f, -1.2f, mulc(BONE, .7f)); for (int k = 0; k < 3; k++) tbox(0, 8.2f + k * 1.75f, -1.5f, 4.2f + k * .7f, .85f, 2.8f, 4.4f + k * .7f, 2.7f, T_W, T_W, BONE, mulc(BONE, .84f), NB | NL | NR | (k < 2 ? NT : 0)); skull(0, 13.9f, -.8f, 5.f, BONE);
    prism(5, 0, 18.4f, -.8f, 2.2f, 2.6f, 1.f, T_W, y, (col){ 0 }); for (int k = 0; k < 3; k++) f3(-1.4f + k * 1.4f, 19.2f, 1.3f, 1.8f, 1.2f, y);
}
static void m_volcano(void)
{
    static const float R[4] = { 11.6f, 8.2f, 5.4f, 3.6f }, Y[4] = { 0, 5.4f, 11.4f, 16.6f }, W[9] = { 1, .94f, 1.03f, .92f, 1, .95f, 1.03f, .93f, 1.02f }; static const unsigned c[3] = { 0x86a850, 0xa07a62, 0x7a5a58 }; int n = 9;
    for (int j = 0; j < 3; j++) for (int k = 0; k < n; k++) { float a = k * 2 * (float)M_PI / n + .2f, b = a + 2 * (float)M_PI / n, p = W[k], q = W[(k + 1) % n]; quad((const float[4][3]){ { cosf(b) * R[j] * q, Y[j], sinf(b) * R[j] * q }, { cosf(a) * R[j] * p, Y[j], sinf(a) * R[j] * p }, { cosf(a) * R[j + 1] * p, Y[j + 1], sinf(a) * R[j + 1] * p }, { cosf(b) * R[j + 1] * q, Y[j + 1], sinf(b) * R[j + 1] * q } }, T_W, mulc(rgb(c[j]), k & 1 ? 1 : 1.1f), .92f, 1); }
    oct(0, 16.3f, 0, 3.4f, 3, rgb(0xff7a2a)); oct(0, 16.5f, 0, 2.f, 3, rgb(0xffe14d));
    for (int k = 0; k < 3; k++) { static const float A[3] = { 1.25f, 1.95f, .55f }; float a = A[k], x = cosf(a), z = sinf(a), w = .95f; for (int j = 2; j >= (k == 0 ? 0 : 1); j--) { float r0 = R[j] * 1.02f + .15f, r1 = R[j + 1] * 1.02f + .15f; quad((const float[4][3]){ { x * r0 - z * w, Y[j], z * r0 + x * w }, { x * r0 + z * w, Y[j], z * r0 - x * w }, { x * r1 + z * w * .8f, Y[j + 1], z * r1 - x * w * .8f }, { x * r1 - z * w * .8f, Y[j + 1], z * r1 + x * w * .8f } }, T_W, rgb(j == 2 ? 0xffc23a : j == 1 ? 0xff8a2b : 0xff5a2a), 1, 1); } }
    for (int k = 0; k < 2; k++) { float x = -.5f + k * 1.2f, y = 17.f + k * 2.4f, r = 1.7f + k * .5f; col s = rgb(0xc4bcc8); prism(5, x, y, -.5f * k, r * .7f, r, r * .7f, T_W, mulc(s, .9f), (col){ 0 }); prism(5, x, y + r * .7f, -.5f * k, r, r * .2f, r * .8f, T_W, s, (col){ 0 }); }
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
    { "BONES", m_bones, .55f, 2 }, { "GHOST", m_ghost, .6f, 3 }, { "PENGUIN", m_penguin, .5f, 2 }, { "RAPTOR", m_raptor, .95f, 5 },
    { "BONEMAN", m_boneman, 3.3f, 55 }, { "PUMPKING", m_pumpking, 3.1f, 50 }, { "ROBOT", m_robot, 3.6f, 60 }, { "SNOWGIANT", m_snowgiant, 3.2f, 50 }, { "GINGERMAN", m_ginger_man, 3.2f, 50 }, { "CACTUSMAN", m_cactusman, 3.1f, 50 },
    { "CRAB", m_crab, 4.2f, 60 }, { "DUCK", m_duck, 3.6f, 52 }, { "REX", m_rex, 4.6f, 80 }, { "LONGNECK", m_longneck, 5.6f, 110 }, { "ELEPHANT", m_elephant, 3.f, 42 },
    { "DEADTREE", m_deadtree, 1.6f, 4 }, { "GRAVE", m_grave, .85f, 2 }, { "PUMPKIN", m_pumpkin, .9f, 2 }, { "CRYPT", m_crypt, 4.6f, 30 }, { "HAUNTED", m_haunted, 6.2f, 58 },
    { "FERN", m_fern, .95f, 2 }, { "EGG", m_egg, .95f, 4 }, { "HUT", m_hut, 4.4f, 28 }, { "TEMPLE", m_temple, 8.6f, 115 }, { "CAMP", m_camp, 2.1f, 9 },
    { "CAROUSEL", m_carousel, 5.6f, 52 }, { "HELTER", m_helter, 4.f, 44 }, { "POPCORN", m_popcorn, 1.3f, 5 },
    { "COIN", m_coin, .4f, 2 }, { "CHEST", m_chest, 1.25f, 12 }, { "BOMB", m_bomb, .5f, 0 }, { "BIGBOMB", m_bigbomb, 1.7f, 0 },
    { "CLOCK", m_clock, 12.2f, 220 }, { "KRAKEN", m_kraken, 12.2f, 220 }, { "YETI", m_yeti, 12.2f, 220 }, { "MECHA", m_mecha, 12.6f, 240 }, { "CASTLE", m_castle, 12.2f, 220 }, { "BONEKING", m_boneking, 12.2f, 220 }, { "VOLCANO", m_volcano, 12.4f, 230 }, { "BIGTOP", m_bigtop, 12.2f, 220 },
    { "POWER", m_power, 99, 0 },            /* a power-up; not a thing in the city */
};
#define N_MODELS ((int)(sizeof MODELS / sizeof MODELS[0]))
