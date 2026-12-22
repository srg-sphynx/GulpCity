/* world.h: the city, what is in it, and the holes that eat it. Units are metres and seconds;
 * x runs right, z towards the camera. The simulation runs in fixed steps of STEP. */
#define STEP     (1.f / 60)
#define NB       6                      /* blocks each way */
#define BLOCK    40.f                   /* a block with the road on its left and top */
#define ROAD     8.f
#define MAP      (NB * BLOCK + ROAD)
#define MAXOBJ   2000
#define MAXMOVE  84
#define CELLS    32                     /* 8 m cells for finding what is near */
#define NHOLES   8
enum { DOWNTOWN, BEACH, SNOW, NEON };
enum { CLASSIC, BATTLE, SOLO, N_MODES };
enum { GONE, STILL, MOVE, LEAN, FALL };
enum { G_GRASS, G_PLAZA, G_LOT, G_SAND };

typedef struct {
    float x, y, z, yaw, lx, lz, tilt, tv, vy, vx, vz;   /* lx, lz: which way it leans */
    uint32_t paint; int16_t next, cell; uint8_t model, state, hole, touched; float ghost;
} obj_t;
typedef struct { int16_t o; uint8_t dir, walks; float speed, pace, scare, wait; } mover_t;
typedef struct {
    float x, z, vx, vz, r, score, dx, dz;               /* dx, dz: where it is steering, length 0..1 */
    float back, dying, grow, spin, boost;               /* back: seconds until it returns */
    float tx, tz, think, skill; int tgt, prey;
    int alive, level, eaten, kills, skin, ai, by, rank;
    const char *name;
} hole_t;
typedef struct { float x, z, t; int pts, big; } pop_t;
typedef struct { float x, y, z, vx, vy, vz, t, life, size; uint32_t c; } bit_t;

static obj_t   ob[MAXOBJ]; static int n_ob;
static mover_t mo[MAXMOVE]; static int n_mo;
static int16_t head[CELLS * CELLS];
static hole_t  ho[NHOLES]; static int n_ho;
static uint8_t mat[NB][NB][4];
static pop_t   pop[8]; static bit_t bits[48]; static int pop_at, bit_at;
static uint32_t rng;
static struct {
    int mode, theme, playing, over, day; float left, t, total, gone;    /* total, gone: points in the city, eaten by the player */
    int count[N_MODELS];                /* eaten by the player this round */
    int feed_a, feed_b; float feed_t;   /* who ate whom, for the message line */
    int alive, shake_big; float level_up, hurt;
} g;

/* hole radius by level, and the points each level takes */
#define LEVELS 13
static const float LEVEL_R[LEVELS] = { 1.15f, 1.6f, 2.2f, 2.9f, 3.7f, 4.7f, 5.8f, 6.9f, 8.1f, 9.4f, 10.8f, 12.3f, 14.f };
static const int LEVEL_P[LEVELS] = { 0, 6, 18, 42, 84, 150, 250, 390, 580, 830, 1150, 1560, 2100 };

static uint32_t rand32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rnd(void) { return (float)(rand32() >> 8) * (1.f / 16777216.f); }
static float span(float a, float b) { return a + (b - a) * rnd(); }
static int   pick(int n) { return (int)(rnd() * (float)n) % n; }

static const uint32_t CAR_C[8] = { 0xff5a5f, 0x3b9bff, 0xffc93c, 0xffffff, 0x57d08a, 0x5b6480, 0xff9a3c, 0xb98cff };
static const uint32_t WALL_C[4][6] = {
    { 0xffe3c2, 0xffc9b0, 0xcfe6ff, 0xfff3c4, 0xd9f2d0, 0xf3d6f0 }, { 0xffd0c2, 0xfff0b8, 0xb8f0e6, 0xffffff, 0xffc6dc, 0xc9e4ff },
    { 0xffd9c9, 0xe8d3bd, 0xd5e6f7, 0xffe9c4, 0xf5c9c9, 0xdfe6f2 }, { 0xc8b8ff, 0xffb0e4, 0xa8e8ff, 0xb8c0ff, 0xffd0f0, 0x9fd8ff } };
static const uint32_t TALL_C[4][5] = {
    { 0xffffff, 0xdfeeff, 0xffe9d5, 0xd3e8e2, 0xf0dcd2 }, { 0xffffff, 0xffe0d0, 0xd0f5f0, 0xfff2c9, 0xe5ecff },
    { 0xffffff, 0xd9e6f7, 0xf0dcd2, 0xe3ecf5, 0xcfdcf0 }, { 0xb8b0ff, 0xff9fe0, 0x9fe4ff, 0xd0a8ff, 0xa8b8ff } };
static const uint32_t LEAF_C[4][3] = { { 0x62c04a, 0x7fd257, 0xf2a14a }, { 0x5fcb5a, 0x86dc66, 0x4fbf7a }, { 0xe4f0fb, 0xf5faff, 0xd3e5f6 }, { 0x4fd8b0, 0xb470ff, 0xff70c8 } };

/* ---- placing things ---- */
static int cell_of(float x, float z) { return clampi((int)(z * .125f), 0, CELLS - 1) * CELLS + clampi((int)(x * .125f), 0, CELLS - 1); }
static void link_obj(int i) { int c = cell_of(ob[i].x, ob[i].z); ob[i].cell = (int16_t)c; ob[i].next = head[c]; head[c] = (int16_t)i; }
static void unlink_obj(int i)
{
    int16_t *p = &head[ob[i].cell];
    while (*p >= 0 && *p != i) p = &ob[*p].next;
    if (*p == i) *p = ob[i].next;
}
static float foot(int m) { return (MODEL[m].hx + MODEL[m].hz) * .5f; }
static int put(int m, float x, float z, float yaw, uint32_t paint)
{
    obj_t *o;
    if (n_ob == MAXOBJ || x < .5f || z < .5f || x > MAP - .5f || z > MAP - .5f) return -1;
    o = &ob[n_ob];
    *o = (obj_t){ .x = x, .z = z, .yaw = yaw, .lx = 1, .paint = paint, .model = (uint8_t)m, .state = STILL };
    link_obj(n_ob);
    g.total += (float)MODEL[m].pts;
    return n_ob++;
}
static uint32_t car_c(void) { return CAR_C[pick(8)]; }
static uint32_t wall_c(void) { return WALL_C[g.theme][pick(6)]; }
static uint32_t shirt(void) { static const uint32_t c[8] = { 0xff5a5f, 0x3b9bff, 0xffc93c, 0x57d08a, 0xff8fd0, 0xffffff, 0xb98cff, 0xff9a3c }; return c[pick(8)]; }
static void tree(float x, float z)
{
    int m = g.theme == BEACH ? (pick(4) ? M_PALM : M_TREE) : g.theme == SNOW ? M_PINE : pick(5) ? M_TREE : M_PINE;
    put(m, x, z, span(0, 6), LEAF_C[g.theme][pick(3)]);
}
static void odds(float x, float z)          /* something small */
{
    static const uint8_t T[4][8] = {
        { M_BIN, M_FLOWERS, M_HYDRANT, M_CONE, M_BUSH, M_CRATE, M_SIGN, M_BIN }, { M_FLOWERS, M_CRATE, M_BUSH, M_BIN, M_SIGN, M_BARREL, M_FLOWERS, M_CONE },
        { M_SNOWMAN, M_GIFT, M_BIN, M_GIFT, M_CRATE, M_SNOWMAN, M_SIGN, M_CONE }, { M_BARREL, M_CRATE, M_SIGN, M_BIN, M_CONE, M_FLOWERS, M_BARREL, M_SIGN } };
    int m = T[g.theme][pick(8)];
    put(m, x, z, m == M_SIGN || m == M_BIN ? 0 : span(-.5f, .5f), shirt());
}
static void person(float x, float z) { put(M_PERSON, x, z, span(0, 6), shirt()); }

static void lot_home(float x, float z)
{
    int m = g.theme == SNOW ? (pick(3) ? M_CABIN : M_HOUSE) : pick(3) ? M_HOUSE : M_VILLA, s = pick(2) ? 1 : -1;
    put(m, x - s * 1.2f, z - 1.6f, 0, wall_c());
    tree(x + s * 6.f, z - 5.6f); tree(x + s * 6.2f, z + 1.4f + rnd());
    put(g.theme == SNOW ? M_FENCE : pick(2) ? M_HEDGE : M_FENCE, x - 4.9f, z + 6.8f, 0, 0xffffff);
    put(M_FENCE, x + 4.9f, z + 6.8f, 0, 0xffffff);
    put(M_MAIL, x + 1.9f, z + 6.9f, 0, 0xffffff);
    odds(x - s * 5.8f, z + 4.4f); if (pick(2)) put(M_BUSH, x + s * 3.6f, z + 4.2f, 0, 0xffffff);
    if (!pick(3)) person(x, z + 5);
}
static void lot_shop(float x, float z)
{
    int m = g.theme == NEON ? (pick(3) ? M_ARCADE : M_SHOP) : pick(2) ? M_SHOP : M_CAFE;
    put(m, x, z - 2.8f, 0, wall_c());
    for (int k = 0; k < 2; k++) put(M_TABLE, x - 4.6f + (float)k * 9.f, z + 4.4f + rnd(), 0, shirt());
    put(M_BIN, x - 6.9f, z + 2.4f, 0, 0); odds(x + 6.8f, z + 6.6f); odds(x - 6.6f, z + 6.8f); put(M_FLOWERS, x + .4f, z + 2.3f, 0, 0);
    person(x + span(-2, 2), z + 5.5f); if (pick(2)) person(x + span(-6, 6), z + 6.9f);
}
static void lot_tall(float x, float z, int rich)
{
    int m = g.theme == NEON ? (rich ? (pick(2) ? M_SKY : M_NEON) : pick(2) ? M_NEON : M_BRICK) : rich ? (pick(2) ? M_TOWER : M_SKY) : pick(3) == 0 ? M_OFFICE : pick(2) ? M_BRICK : M_APART;
    put(m, x, z - .8f, 0, TALL_C[g.theme][pick(5)]);
    for (int k = 0; k < 2; k++) put(M_BUSH, x - 3.f + (float)k * 6.f, z + 6.7f, 0, 0);
    put(M_BENCH, x, z + 6.8f, 0, 0); odds(x - 7.f, z + 6.6f); odds(x + 7.1f, z + 6.4f); if (pick(2)) person(x + span(-2, 2), z + 7.6f);
}
static void lot_park(float x, float z)
{
    static const float T[6][2] = { { -5, -5 }, { 5.4f, -4.4f }, { -5.6f, 3.8f }, { 4.6f, 5.2f }, { 0, -6.2f }, { 6.6f, .4f } };
    for (int k = 0; k < 6; k++) if (k < 4 || pick(2)) tree(x + T[k][0] + span(-.7f, .7f), z + T[k][1] + span(-.7f, .7f));
    put(M_BENCH, x - 1.6f, z + 1.f, 0, 0); put(M_BUSH, x + 1.6f, z - 1.8f, 0, 0); put(M_FLOWERS, x + 1.2f, z + 1.4f, 0, 0); put(M_FLOWERS, x - 2.2f, z - 2.4f, 0, 0);
    odds(x - 1.2f, z + 6.4f); person(x + .6f, z + 3.6f); if (pick(2)) person(x - 3, z - .6f);
}
static void lot_cars(float x, float z)
{
    for (int s = 0; s < 2; s++) for (int k = 0; k < 5; k++)
        if (pick(10) < 7) { int v = !pick(4); put(v ? M_VAN : M_CAR, x - 5.9f + (float)k * 2.95f, z + (s ? 4.9f : -4.9f), s ? PI : 0, car_c()); }
    odds(x - 7.4f, z); put(M_LAMP, x + 7.5f, z - .5f, -PI / 2, 0); put(M_CONE, x + 1.f, z + .4f, 0, 0); if (pick(2)) person(x + 3.f, z);
}
static void lot_square(float x, float z)
{
    put(g.theme != SNOW && pick(2) ? M_FOUNTAIN : M_STATUE, x, z - 1.f, 0, 0);
    for (int k = 0; k < 2; k++) { float s = k ? 5.4f : -5.4f; put(M_BENCH, x + s, z - 1, k ? -PI / 2 : PI / 2, 0); put(M_FLOWERS, x + s, z + 4.6f, 0, 0); put(M_LAMP, x + s * 1.2f, z - 6.4f, 0, 0); }
    put(M_KIOSK, x, z + 5.6f, 0, shirt()); for (int k = 0; k < 3; k++) person(x + span(-5, 5), z + 3.f + rnd()); odds(x - 3.2f, z - 6);
}
static void lot_sand(float x, float z)
{
    for (int k = 0; k < 4; k++) { float px = x - 5.f + (float)(k & 1) * 9.4f + rnd(), pz = z - 4.8f + (float)(k >> 1) * 8.f + rnd(); if (pick(3)) put(M_TABLE, px, pz, 0, shirt()); else tree(px, pz); person(px + 1.8f, pz + 1.f); }
    if (pick(3)) put(M_BOAT, x + .4f, z + .6f, span(-.6f, .6f), car_c()); else put(M_KIOSK, x, z, 0, shirt());
    odds(x + 6.6f, z + 6.6f); odds(x - 6.8f, z + 1);
}
static void lot_snow(float x, float z)
{
    put(M_IGLOO, x - 1, z - 2.4f, 0, 0xffffff); put(M_SNOWMAN, x + 4.6f, z + 1.6f, 0, 0); put(M_SNOWMAN, x - 5.6f, z + 4.6f, .3f, 0); tree(x + 5.6f, z - 5.2f); tree(x - 6.2f, z - 5.6f);
    for (int k = 0; k < 4; k++) put(M_GIFT, x - 1.5f + (float)k * 1.7f, z + 4.6f + rnd(), span(0, 1), shirt());
    person(x + 2.6f, z + 6.6f); person(x - 3, z + 6.8f);
}
static void lot_site(float x, float z)
{
    put(M_CRANE, x - 2.4f, z - 3, 0, 0);
    for (int k = 0; k < 3; k++) { put(M_CRATE, x - 5.6f + (float)k * 1.7f, z + 3.4f, span(0, 1), 0); put(M_BARREL, x + 2.2f + (float)k * 1.3f, z + 2.6f, 0, 0); }
    for (int k = 0; k < 5; k++) put(M_CONE, x - 6.4f + (float)k * 3.2f, z + 7, 0, 0);
    put(M_TRUCK, x + 5.2f, z - 3.f, 0, car_c()); person(x, z + 5);
}
static void block(int bx, int bz)
{
    float x = (float)bx * BLOCK + ROAD, z = (float)bz * BLOCK + ROAD, cx = x + 16, cz = z + 16;
    int edge = bx == 0 || bz == 0 || bx == NB - 1 || bz == NB - 1, mid = bx >= 2 && bx <= 3 && bz >= 2 && bz <= 3;
    int land = bx == 1 && bz == 1 ? 1 : bx == 4 && bz == 4 ? 2 : bx == 4 && bz == 1 ? 3 : 0;
    if (land == 1) {                        /* the stadium, or the great tree */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = g.theme == SNOW ? G_PLAZA : G_GRASS;
        if (g.theme == SNOW) { put(M_XMAS, cx, cz - 2, 0, 0); for (int k = 0; k < 12; k++) { float a = (float)k * PI / 6; put(M_GIFT, cx + cosine(a) * span(6.5f, 9), cz - 2 + sine(a) * span(6.5f, 9), span(0, 1), shirt()); } for (int k = 0; k < 7; k++) person(cx + span(-13, 13), cz + span(8, 13)); for (int k = 0; k < 4; k++) put(M_BENCH, cx - 10.5f + (float)k * 7, cz + 14, 0, 0); }
        else { put(M_STADIUM, cx, cz, 0, 0); for (int k = 0; k < 6; k++) { person(cx - 13 + (float)k * 5.2f, cz + 14.2f); if (k & 1) put(M_FLOWERS, cx - 12 + (float)k * 5, cz - 14.4f, 0, 0); } }
        for (int k = 0; k < 4; k++) tree(cx + (k & 1 ? 14.f : -14.f), cz + (k & 2 ? 13.6f : -13.6f));
        return;
    }
    if (land == 2) {                        /* the fair */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = G_PLAZA;
        put(M_WHEEL, cx, cz - 7, 0, 0);
        for (int k = 0; k < 4; k++) { put(M_KIOSK, cx - 11.4f + (float)k * 7.6f, cz + 4, 0, shirt()); put(M_TABLE, cx - 11.f + (float)k * 7.4f, cz + 10.4f, 0, shirt()); person(cx + span(-13, 13), cz + 7); person(cx + span(-13, 13), cz + 13.6f); }
        for (int k = 0; k < 2; k++) { put(M_LAMP, cx + (k ? 13.f : -13.f), cz - 12, 0, 0); put(M_FLOWERS, cx + (k ? 9.f : -9.f), cz + .4f, 0, 0); tree(cx + (k ? 13.f : -13.f), cz - 5); }
        return;
    }
    if (land == 3 && g.theme != NEON) {     /* the lighthouse, or the water tank */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = g.theme == BEACH ? G_SAND : G_GRASS;
        put(g.theme == BEACH ? M_LIGHTHOUSE : M_TANK, cx, cz - 2, 0, 0);
        for (int k = 0; k < 9; k++) { float a = (float)k * 2 * PI / 9 + .3f; tree(cx + cosine(a) * 11.5f, cz + sine(a) * 11.5f); if (k & 1) put(M_BENCH, cx + cosine(a) * 7.5f, cz + sine(a) * 7.5f, 0, 0); else person(cx + cosine(a) * 7, cz + sine(a) * 7); }
        return;
    }
    for (int k = 0; k < 4; k++) {
        float lx = x + 8 + (float)(k & 1) * 16, lz = z + 8 + (float)(k >> 1) * 16; int q = pick(100), m = G_GRASS;
        if (mid) { if (q < 62) { m = G_PLAZA; lot_tall(lx, lz, 1); } else if (q < 82) { m = G_PLAZA; lot_tall(lx, lz, 0); } else { m = G_PLAZA; lot_square(lx, lz); } }
        else if (edge) {
            if (g.theme == BEACH && (bz == NB - 1 || bx == NB - 1)) { m = G_SAND; lot_sand(lx, lz); }
            else if (q < 46) lot_home(lx, lz);
            else if (q < 66) lot_park(lx, lz);
            else if (q < 80) { m = G_PLAZA; lot_shop(lx, lz); }
            else if (q < 92) { m = G_LOT; lot_cars(lx, lz); }
            else if (g.theme == SNOW) lot_snow(lx, lz); else if (g.theme == BEACH) { m = G_SAND; lot_sand(lx, lz); } else { m = G_LOT; lot_site(lx, lz); }
        } else {
            if (q < 30) { m = G_PLAZA; lot_shop(lx, lz); }
            else if (q < 56) { m = G_PLAZA; lot_tall(lx, lz, 0); }
            else if (q < 68) { m = G_LOT; lot_cars(lx, lz); }
            else if (q < 80) lot_home(lx, lz);
            else if (q < 90) lot_park(lx, lz);
            else if (g.theme == SNOW) lot_snow(lx, lz); else { m = G_PLAZA; lot_square(lx, lz); }
        }
        mat[bz][bx][k] = (uint8_t)m;
    }
}
static void add_mover(int m, float x, float z, int dir, float speed, uint32_t paint)
{
    int o; if (n_mo == MAXMOVE) return;
    o = put(m, x, z, 0, paint); if (o < 0) return;
    ob[o].state = MOVE; mo[n_mo++] = (mover_t){ .o = (int16_t)o, .dir = (uint8_t)dir, .walks = m == M_PERSON, .speed = speed, .pace = speed };
}
/* dir: 0 right, 1 down, 2 left, 3 up; cars keep right */
static const float DX[4] = { 1, 0, -1, 0 }, DZ[4] = { 0, 1, 0, -1 };
static void build_city(int theme, uint32_t seed)
{
    rng = seed ? seed : 1; for (int i = 0; i < 8; i++) rand32();
    n_ob = n_mo = 0; g.theme = theme; g.total = 0;
    for (int i = 0; i < CELLS * CELLS; i++) head[i] = -1;
    for (int z = 0; z < NB; z++) for (int x = 0; x < NB; x++) block(x, z);
    for (int a = 0; a <= NB; a++) for (int b = 0; b < NB; b++) for (int v = 0; v < 2; v++) {   /* street furniture, one stretch of road at a time */
        float mid = (float)a * BLOCK + 4, s = (float)b * BLOCK + ROAD; int o = pick(6);
        #define ROADSIDE(m, along, off, yaw, c) (v ? put(m, mid + (off), s + (along), (yaw), c) : put(m, s + (along), mid + (off), (yaw) - PI / 2, c))
        ROADSIDE(M_LAMP, 5.f, 3.4f, -PI / 2, 0); ROADSIDE(M_LAMP, 25.f, -3.4f, PI / 2, 0);
        ROADSIDE(M_LIGHT, .6f, -3.3f, PI / 2, 0);
        if (o == 0) ROADSIDE(M_HYDRANT, 14.f, 3.3f, 0, 0);
        if (o == 1) ROADSIDE(M_BIN, 12.f, -3.3f, 0, 0);
        if (o == 2 && !v) put(M_STOP, s + 15, mid - 3.f, 0, 0);
        if (o == 3) for (int k = 0; k < 3; k++) ROADSIDE(M_CONE, 14.f + (float)k * 1.5f, 1.6f, 0, 0);
        if (o == 4 && a && a < NB && !v && !pick(2)) put(M_BILLBOARD, s + 9, mid - 3.1f, 0, 0);
        if (pick(2)) ROADSIDE(M_HYDRANT, 20.f, 3.3f, 0, 0);
    }
    for (int k = 0; k < 30; k++) {
        int v = k & 1, a = pick(NB + 1), d = v ? (pick(2) ? 1 : 3) : (pick(2) ? 0 : 2), m = k < 4 ? M_BUS : k < 7 ? M_TRUCK : k < 11 ? M_VAN : M_CAR;
        float mid = (float)a * BLOCK + 4, s = span(12, MAP - 12), side = 1.75f * (v ? (d == 1 ? -1.f : 1.f) : (d == 0 ? 1.f : -1.f));
        add_mover(m, v ? mid + side : s, v ? s : mid + side, d, m == M_BUS || m == M_TRUCK ? 5.f : span(6, 8.5f), car_c());
    }
    for (int k = 0; k < 50; k++) {
        int v = k & 1, a = pick(NB + 1), d = v ? (pick(2) ? 1 : 3) : (pick(2) ? 0 : 2); float mid = (float)a * BLOCK + 4 + (pick(2) ? 3.f : -3.f), s = span(6, MAP - 6);
        add_mover(M_PERSON, v ? mid : s, v ? s : mid, d, span(1.1f, 1.9f), shirt());
    }
}

/* ---- effects ---- */
static void puff(float x, float z, float r, int n, uint32_t c)
{
    for (int k = 0; k < n; k++) { float a = span(0, 2 * PI); bits[bit_at] = (bit_t){ x + cosine(a) * r, .3f, z + sine(a) * r, cosine(a) * r * span(.4f, 1.6f), span(3, 6) * (1 + r * .15f), sine(a) * r * span(.4f, 1.6f), 0, span(.35f, .6f), r * span(.08f, .17f) + .08f, c }; bit_at = (bit_at + 1) % 48; }
}

/* ---- holes ---- */
static float speed_of(const hole_t *h) { return 6.4f + h->r * .95f; }
static int level_for(float score) { int l = 0; while (l + 1 < LEVELS && score >= (float)LEVEL_P[l + 1]) l++; return l; }
static void give(int i, float pts)
{
    hole_t *h = &ho[i]; int l;
    h->score += pts; l = level_for(h->score);
    if (l > h->level) { h->level = l; h->grow = 1; if (!i) g.level_up = 1.6f; }
    h->level = l;
}
static void spawn(int i, int far_from_all)
{
    hole_t *h = &ho[i]; float bx = MAP / 2, bz = MAP / 2, best = -1;
    for (int t = 0; t < 12; t++) {
        float x = (float)(1 + pick(NB - 1)) * BLOCK + 4, z = (float)(1 + pick(NB - 1)) * BLOCK + 4, d = 1e9f;
        for (int k = 0; k < n_ho; k++) if (k != i && ho[k].alive) d = minf(d, (ho[k].x - x) * (ho[k].x - x) + (ho[k].z - z) * (ho[k].z - z));
        if (d > best) { best = d; bx = x; bz = z; }
        if (!far_from_all) break;
    }
    h->x = clampf(bx, 5, MAP - 5); h->z = clampf(bz, 5, MAP - 5); h->vx = h->vz = h->dx = h->dz = 0; h->alive = 1; h->dying = 0; h->back = 0; h->tgt = h->prey = -1; h->think = rnd() * .3f; h->r = .1f; h->boost = 1.5f;
}
static void eat_hole(int a, int b)              /* a eats b */
{
    hole_t *h = &ho[a], *v = &ho[b];
    v->alive = 0; v->dying = 1; v->by = a; v->back = 3.2f; h->kills++;
    give(a, 20 + v->score * .3f);
    v->score = (float)(int)(v->score * .75f); v->level = level_for(v->score);
    g.feed_a = a; g.feed_b = b; g.feed_t = 3; g.alive--;
    if (!a && g.playing) { pop[pop_at] = (pop_t){ v->x, v->z, 0, (int)(20 + v->score * .4f), 2 }; pop_at = (pop_at + 1) % 8; }
    if (!b) g.hurt = 1;
    puff(v->x, v->z, h->r * .8f, 14, 0xffffff);
}
static void swallow(int i)
{
    obj_t *o = &ob[i]; int pts = MODEL[o->model].pts, big = MODEL[o->model].need > 5; hole_t *h = &ho[o->hole];
    if (o->touched == 2) return;
    o->touched = 2; give(o->hole, (float)pts); h->eaten++;
    if (!o->hole && g.playing) {
        pop_t *p = &pop[(pop_at + 7) % 8];
        g.gone += (float)pts; g.count[o->model]++;
        if (p->t < .22f && !big && !p->big && p->pts) { p->pts += pts; p->t = minf(p->t, .06f); }        /* small bites add up into one number */
        else { pop[pop_at] = (pop_t){ h->x + span(-.3f, .3f) * h->r, h->z, 0, pts, big }; pop_at = (pop_at + 1) % 8; }
    }
    if (big) { puff(h->x, h->z, h->r, 10, mixhex(o->paint ? o->paint : 0xffffff, 0xffffff, .4f)); if (!o->hole) g.shake_big = 10; }
}

static void near_hole(int hi)
{
    hole_t *h = &ho[hi]; float reach = h->r + 9.f;
    int c0 = clampi((int)((h->x - reach) * .125f), 0, CELLS - 1), c1 = clampi((int)((h->x + reach) * .125f), 0, CELLS - 1), d0 = clampi((int)((h->z - reach) * .125f), 0, CELLS - 1), d1 = clampi((int)((h->z + reach) * .125f), 0, CELLS - 1);
    for (int cz = d0; cz <= d1; cz++) for (int cx = c0; cx <= c1; cx++)
        for (int i = head[cz * CELLS + cx]; i >= 0; i = ob[i].next) {
            obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model]; float dx, dz, d, f = foot(o->model);
            if (o->state == FALL) continue;
            dx = h->x - o->x; dz = h->z - o->z; d = root(dx * dx + dz * dz);
            if (d > h->r + f) continue;
            if (d > .01f) { dx /= d; dz /= d; } else { dx = 1; dz = 0; }
            if (h->r >= m->need) {
                if (d < h->r * .9f - .1f * minf(f, h->r) || o->tilt > .75f) {
                    if (o->state == MOVE || o->tilt < .02f) { o->lx = dx; o->lz = dz; }
                    o->state = FALL; o->hole = (uint8_t)hi; o->vy = -1.f; o->tv = maxf(o->tv, .25f) + 1.1f / (1 + m->h * .22f); o->vx = h->vx * .5f; o->vz = h->vz * .5f;
                } else if (d < h->r + f * .4f) {        /* over the edge: tips in, slides */
                    float over = 1 - clampf((d - h->r * .8f) / (h->r * .2f + f * .4f), 0, 1);
                    if (o->state != LEAN) { o->lx = dx; o->lz = dz; o->state = LEAN; }
                    o->lx = lerpf(o->lx, dx, .2f); o->lz = lerpf(o->lz, dz, .2f);
                    { float l = root(o->lx * o->lx + o->lz * o->lz); if (l > .01f) { o->lx /= l; o->lz /= l; } }
                    o->tv += (1.5f + 9.f * over) / (1 + m->h * .1f) * STEP * 3; o->touched = 1;
                    o->x += dx * (1 + 5 * over) * STEP; o->z += dz * (1 + 5 * over) * STEP;
                }
            } else if (d < h->r + f * .55f && o->state != MOVE) {   /* too big yet: it shudders */
                if (o->state != LEAN) { o->lx = dx; o->lz = dz; o->state = LEAN; }
                o->tv += (.055f + .02f * sine(g.t * 38) - o->tilt) * 60 * STEP; o->tv *= .8f; o->touched = 1;
            }
        }
}
static void step_objects(void)
{
    for (int i = 0; i < n_ob; i++) {
        obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model];
        if (o->state == LEAN) {
            if (o->touched != 1) { o->tv += (-o->tilt * 70) * STEP; o->tv *= .92f; if (fabs_(o->tilt) < .01f && fabs_(o->tv) < .05f) { o->tilt = o->tv = 0; o->state = STILL; } }
            o->tilt = clampf(o->tilt + o->tv * STEP, -.1f, 1.4f); o->touched = 0;
        } else if (o->state == FALL) {
            hole_t *h = &ho[o->hole]; float grav = 26.f + h->r * 1.6f, dx, dz, d, room;
            o->vy -= grav * STEP; o->y += o->vy * STEP;
            o->tilt = minf(o->tilt + o->tv * STEP, m->h > 6 ? .7f : 2.6f);
            dx = o->x - h->x; dz = o->z - h->z; d = root(dx * dx + dz * dz); room = maxf(0, h->r - foot(o->model) * .95f);
            if (h->alive) { if (d > room) { float k = minf(1, 9 * STEP), n = lerpf(d, room, k); n = minf(n, h->r); if (d > .001f) { o->x = h->x + dx / d * n; o->z = h->z + dz / d * n; } } o->x += h->vx * STEP * .6f; o->z += h->vz * STEP * .6f; }
            if (o->y < -minf(m->h * .55f, 2.2f + h->r * .3f)) swallow(i);
            if (o->y < -m->h - h->r * 1.6f - 3) { unlink_obj(i); o->state = GONE; }
        }
    }
}
static int hole_near(float x, float z, float pad, float *dx, float *dz)
{
    for (int k = 0; k < n_ho; k++) if (ho[k].alive) { float a = x - ho[k].x, b = z - ho[k].z, r = ho[k].r + pad; if (a * a + b * b < r * r) { float d = root(a * a + b * b) + .01f; *dx = a / d; *dz = b / d; return 1; } }
    return 0;
}
static void step_movers(void)
{
    static uint32_t turn; turn++;
    for (int i = 0; i < n_mo; i++) {
        mover_t *m = &mo[i]; obj_t *o = &ob[m->o]; float fx = DX[m->dir], fz = DZ[m->dir], yaw, dy, want = m->pace, ex, ez;
        if (o->state != MOVE) continue;
        if (m->walks && (turn + (uint32_t)i) % 6 == 0) { if (hole_near(o->x, o->z, 5.5f, &ex, &ez)) { m->scare = 1.2f; o->lx = ex; o->lz = ez; } }
        if (!m->walks && (turn + (uint32_t)i) % 8 == 0) {       /* brake behind another car; swerve for no one */
            m->wait = 0;
            for (int k = 0; k < n_mo; k++) if (k != i && !mo[k].walks && ob[mo[k].o].state == MOVE) { float a = ob[mo[k].o].x - o->x, b = ob[mo[k].o].z - o->z, f = a * fx + b * fz, s = fabs_(a * fz) + fabs_(b * fx); if (f > 0 && f < 9 && s < 1.6f && (mo[k].dir == m->dir || k < i)) m->wait = 1; }
        }
        if (m->wait > 0) want = 0;
        if (m->scare > 0) { m->scare -= STEP; want = 4.6f; fx = o->lx; fz = o->lz; }
        m->speed += clampf(want - m->speed, -14 * STEP, 8 * STEP);
        {
            float ox = o->x, oz = o->z, rx = (o->x - 4) / BLOCK, rz = (o->z - 4) / BLOCK; int c;
            o->x = clampf(o->x + fx * m->speed * STEP, .7f, MAP - .7f); o->z = clampf(o->z + fz * m->speed * STEP, .7f, MAP - .7f);
            if (m->scare <= 0) {
                /* passing the middle of a crossing: maybe turn; never drive off the map */
                float p0 = m->dir & 1 ? rz : rx, p1 = ((m->dir & 1 ? o->z : o->x) - 4) / BLOCK, off = m->walks ? 3.f / BLOCK : 1.75f / BLOCK; int n = (int)(maxf(p0, p1) + .5f + 1e-4f), at;
                float back = m->walks ? 0 : off;
                /* the point where the lane it would turn into begins */
                float mark = (float)n + ((m->dir == 0 || m->dir == 1) ? back : -back);
                at = (p0 < mark) != (p1 < mark);
                if (at) {
                    int end = (m->dir == 0 || m->dir == 1) ? n >= NB : n <= 0, side = pick(2) ? 1 : 3;
                    if (end || pick(3) == 0) {
                        int nd = (m->dir + side) & 3; float cx = (float)(int)(rx + .5f) * BLOCK + 4, cz = (float)(int)(rz + .5f) * BLOCK + 4;
                        int gx = (int)(rx + .5f), gz = (int)(rz + .5f);
                        if ((nd == 0 && gx >= NB) || (nd == 2 && gx <= 0) || (nd == 1 && gz >= NB) || (nd == 3 && gz <= 0)) nd = (nd + 2) & 3;
                        m->dir = (uint8_t)nd;
                        if (!m->walks) { if (nd & 1) o->x = cx + (nd == 1 ? -1.75f : 1.75f); else o->z = cz + (nd == 0 ? 1.75f : -1.75f); }
                    }
                }
            } else if (o->x == ox && o->z == oz) m->scare = 0;
            c = cell_of(o->x, o->z); if (c != o->cell) { unlink_obj(m->o); link_obj(m->o); }
        }
        yaw = fabs_(fx) > fabs_(fz) ? (fx > 0 ? PI / 2 : -PI / 2) : fz > 0 ? 0 : PI;
        dy = yaw - o->yaw; while (dy > PI) dy -= 2 * PI; while (dy < -PI) dy += 2 * PI;
        o->yaw += dy * minf(1, 9 * STEP);
        o->y = m->walks ? fabs_(sine(g.t * (m->scare > 0 ? 17.f : 9.f) + (float)i)) * .09f : 0;
    }
}

/* ---- rivals ---- */
static void think(int hi)
{
    hole_t *h = &ho[hi]; float best = 0, fear_x = 0, fear_z = 0; int fear = 0, bt = -1;
    h->think = span(.22f, .5f) * (1.6f - h->skill * .6f); h->prey = -1;
    for (int k = 0; k < n_ho; k++) {
        float dx = ho[k].x - h->x, dz = ho[k].z - h->z, d;
        if (k == hi || !ho[k].alive) continue;
        d = root(dx * dx + dz * dz);
        if (ho[k].r > h->r * 1.12f && d < ho[k].r + h->r + 7 + ho[k].r * .6f) { float w = 1 / (d + .1f); fear = 1; fear_x -= dx * w; fear_z -= dz * w; }
        if (h->r > ho[k].r * 1.15f && d < h->r * 3.2f + 10 && h->skill > .45f && ho[k].boost <= 0) { float v = (30 + ho[k].score * .3f) * h->skill / (d + 6); if (v > best) { best = v; h->prey = k; } }
    }
    if (fear) { float l = root(fear_x * fear_x + fear_z * fear_z) + .001f; h->tx = clampf(h->x + fear_x / l * 24, 4, MAP - 4); h->tz = clampf(h->z + fear_z / l * 24, 4, MAP - 4); if (fabs_(h->tx - h->x) + fabs_(h->tz - h->z) < 8) { h->tx = MAP - h->tx; } h->tgt = -1; h->prey = -1; return; }
    for (int s = 0, i = pick(n_ob), n = mini(n_ob, 420); s < n; s++, i = i + 3 >= n_ob ? (i + 3) % n_ob : i + 3) {
        const obj_t *o = &ob[i]; float dx, dz, d, v;
        if ((o->state != STILL && o->state != MOVE && o->state != LEAN) || MODEL[o->model].need > h->r) continue;
        dx = o->x - h->x; dz = o->z - h->z; d = root(dx * dx + dz * dz);
        v = ((float)MODEL[o->model].pts + .8f) * (.6f + .8f * h->skill * rnd() + .4f) / (d + 3 + h->r);
        if (i == h->tgt) v *= 1.5f;
        if (v > best) { best = v; bt = i; h->prey = -1; }
    }
    h->tgt = bt;
    if (bt < 0 && h->prey < 0) { h->tx = span(12, MAP - 12); h->tz = span(12, MAP - 12); h->think = 1.5f; }
}
static void steer(int hi)
{
    hole_t *h = &ho[hi]; float dx, dz, d;
    h->think -= STEP; if (h->think <= 0) think(hi);
    if (h->prey >= 0 && ho[h->prey].alive) { h->tx = ho[h->prey].x + ho[h->prey].vx * .4f; h->tz = ho[h->prey].z + ho[h->prey].vz * .4f; }
    else if (h->tgt >= 0) { if (ob[h->tgt].state == GONE || ob[h->tgt].state == FALL) h->think = minf(h->think, .06f); else { h->tx = ob[h->tgt].x; h->tz = ob[h->tgt].z; } }
    dx = h->tx - h->x; dz = h->tz - h->z; d = root(dx * dx + dz * dz);
    if (d > .3f) { float k = clampf(d / 1.5f, .35f, 1) * (.72f + .28f * h->skill); h->dx = lerpf(h->dx, dx / d * k, .13f); h->dz = lerpf(h->dz, dz / d * k, .13f); } else h->dx = h->dz = 0;
}
static void step_holes(void)
{
    for (int i = 0; i < n_ho; i++) {
        hole_t *h = &ho[i]; float want, sp;
        if (!h->alive) {
            if (h->dying > 0) { hole_t *k = &ho[h->by]; h->dying -= STEP * 2.2f; h->x = lerpf(h->x, k->x, .12f); h->z = lerpf(h->z, k->z, .12f); }
            if (g.mode != BATTLE && !g.over) { h->back -= STEP; if (h->back <= 0) { spawn(i, 1); g.alive++; } }
            continue;
        }
        if (h->ai) steer(i);
        want = LEVEL_R[h->level] + (h->level + 1 < LEVELS ? .45f * (LEVEL_R[h->level + 1] - LEVEL_R[h->level]) * (h->score - (float)LEVEL_P[h->level]) / (float)(LEVEL_P[h->level + 1] - LEVEL_P[h->level]) : 0);
        h->r += (want - h->r) * minf(1, 5 * STEP); h->grow = maxf(0, h->grow - STEP * 1.6f); h->boost = maxf(0, h->boost - STEP);
        sp = speed_of(h);
        h->vx += (h->dx * sp - h->vx) * minf(1, 11 * STEP); h->vz += (h->dz * sp - h->vz) * minf(1, 11 * STEP);
        h->x = clampf(h->x + h->vx * STEP, minf(h->r * .6f, 5), MAP - minf(h->r * .6f, 5)); h->z = clampf(h->z + h->vz * STEP, minf(h->r * .6f, 5), MAP - minf(h->r * .6f, 5));
    }
    for (int a = 0; a < n_ho; a++) for (int b = 0; b < n_ho; b++) {
        float dx = ho[a].x - ho[b].x, dz = ho[a].z - ho[b].z, d;
        if (a == b || !ho[a].alive || !ho[b].alive || ho[b].boost > 0 || ho[a].r < ho[b].r * 1.08f) continue;
        d = ho[a].r - ho[b].r * .35f; if (dx * dx + dz * dz < d * d) eat_hole(a, b);
    }
    for (int a = 0; a < n_ho; a++) { ho[a].rank = 1; for (int b = 0; b < n_ho; b++) if (ho[b].score > ho[a].score || (ho[b].score == ho[a].score && b < a)) ho[a].rank++; }
}
static void step_world(void)
{
    g.t += STEP;
    step_holes();
    for (int i = 0; i < n_ho; i++) if (ho[i].alive) near_hole(i);
    step_objects(); step_movers();
    for (int i = 0; i < 48; i++) if (bits[i].life > 0) { bit_t *b = &bits[i]; b->t += STEP; b->vy -= 16 * STEP; b->x += b->vx * STEP; b->y += b->vy * STEP; b->z += b->vz * STEP; if (b->t > b->life || b->y < 0) b->life = 0; }
    for (int i = 0; i < 8; i++) pop[i].t += STEP;
    g.feed_t = maxf(0, g.feed_t - STEP); g.level_up = maxf(0, g.level_up - STEP); g.hurt = maxf(0, g.hurt - STEP); if (g.shake_big > 0) g.shake_big--;
}

static const char *const NAMES[24] = { "NOM NOM", "PIT BOSS", "HOLEY COW", "SINKY", "MR VOID", "GOBBLE", "BIG DIP", "CRATER", "DROPZ", "MUNCHER", "ABYSS", "POTHOLE", "GULPY", "DONUT", "SLURP", "ZERO", "CHOMP", "BLACKOUT", "MIND GAP", "OOPS", "LUNCH", "VACUUM", "PLOP", "MOLE" };
static void start_round(int mode, int theme, int skin, const char *name, float level, uint32_t seed, int demo)
{
    int used[NHOLES] = { 0 };
    { int day = g.day; g = (__typeof__(g)){ 0 }; g.day = day; }
    build_city(theme, seed);
    g.mode = mode; g.playing = !demo; g.left = mode == BATTLE ? 180 : 120;
    n_ho = mode == SOLO && !demo ? 1 : NHOLES; pop_at = bit_at = 0;
    for (int i = 0; i < 8; i++) pop[i] = (pop_t){ .t = 99 };
    for (int i = 0; i < 48; i++) bits[i].life = 0;
    for (int i = 0; i < NHOLES; i++) ho[i] = (hole_t){ 0 };
    for (int i = 0; i < n_ho; i++) {
        hole_t *h = &ho[i]; int k = pick(24), again;
        do { again = 0; for (int j = 0; j < i; j++) if (used[j] == k) again = 1; if (again) k = (k + 1) % 24; } while (again);
        used[i] = k; h->name = i || demo ? NAMES[k] : name; h->skin = i ? 1 + (skin + i * 2 + pick(2)) % 15 : skin; h->ai = i || demo;
        if (h->skin == skin && i) h->skin = (skin + 1) % 16;
        h->skill = clampf(.12f + level * .035f + span(-.12f, .3f), .08f, 1);
        spawn(i, 1); h->r = LEVEL_R[0]; h->rank = i + 1;
    }
    g.alive = n_ho;
}
