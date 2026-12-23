/* world.h: the city, what is in it, and the holes that eat it. Units are metres and seconds;
 * x runs right, z towards the camera. The simulation runs in fixed steps of STEP. */
#define STEP     (1.f / 60)
#define NB       6                      /* blocks each way */
#define BLOCK    40.f                   /* a block with the road on its left and top */
#define ROAD     8.f
#define MAP      (NB * BLOCK + ROAD)
#define MAXOBJ   2300
#define MAXMOVE  96
#define CELLS    32                     /* 8 m cells for finding what is near */
#define NHOLES   8
enum { DOWNTOWN, BEACH, SNOW, NEON, CANYON, SWEETS, SPOOKY, JUNGLE, FAIR };        /* saves keep the numbers */
/* Four ways to play, then the twists: short rounds with a rule of their own. Saves keep these numbers too. */
enum { JOURNEY, BATTLE, ULTIMATE, HOLE, MONSTERS, GOLD, BOMBS, FLOATY, RUSH, HUNT, N_MODES };
#define N_MAIN 4
#define FINALE 40.f                     /* whoever is swallowed in the last seconds of a battle stays away */
/* clock: seconds at the start, 0 when it counts up; most: what bites can win it up to; first: the size it starts at */
static const struct { uint8_t clock, most, first; } RULE[N_MODES] = { [JOURNEY] = { 120, 120, 0 }, [BATTLE] = { 150, 150, 0 }, [ULTIMATE] = { 0, 0, 0 }, [HOLE] = { 0, 0, 8 }, [MONSTERS] = { 60, 90, 3 }, [GOLD] = { 90, 90, 0 }, [BOMBS] = { 90, 90, 0 }, [FLOATY] = { 90, 90, 2 }, [RUSH] = { 25, 40, 0 }, [HUNT] = { 45, 99, 0 } };
enum { GONE, STILL, MOVE, LEAN, FALL, LOOSE };                  /* LOOSE: knocked free, sliding, rolling or in the air */
enum { MAGNET, TURBO, GIANT, FREEZE, N_POWERS };
enum { G_GRASS, G_PLAZA, G_LOT, G_SAND };

typedef struct {
    float x, y, z, yaw, lx, lz, tilt, tv, vy, vx, vz;   /* lx, lz: which way it leans */
    uint32_t paint; int16_t next, cell; uint8_t model, state, hole, touched; float ghost;
    float edge;                                         /* how far from its middle it pivots: its own edge, or the rim of a hole */
    int8_t swing;                                       /* of its legs */
    uint8_t free;                                       /* turns about its middle, not about the edge it stands on */
} obj_t;
typedef struct { int16_t o; uint8_t dir, walks; float speed, pace, scare, wait, gait; } mover_t;      /* walks: 1 on the pavement, 2 a giant, down the middle of the road */
typedef struct {
    float x, z, vx, vz, r, score, dx, dz;               /* dx, dz: where it is steering, length 0..1 */
    float back, dying, grow, spin, boost;               /* back: seconds until it returns */
    float tx, tz, think, skill, power_t; int tgt, prey, power;
    int alive, level, eaten, kills, skin, ai, by, rank;
    const char *name;
} hole_t;
typedef struct { float x, z, t; int pts, big; } pop_t;
typedef struct { float x, y, z, vx, vy, vz, t, life, size; uint32_t c; } bit_t;
typedef struct { float x, z, wait; int kind; } power_t;                /* lying in the road; wait: until it appears */
#define N_PICKUPS 3

static obj_t   ob[MAXOBJ]; static int n_ob;
static mover_t mo[MAXMOVE]; static int n_mo;
static int16_t head[CELLS * CELLS];
static hole_t  ho[NHOLES]; static int n_ho;
static uint8_t mat[NB][NB][4];
static pop_t   pop[8]; static bit_t bits[48]; static int pop_at, bit_at;
static power_t pu[N_PICKUPS];
static uint32_t rng;
static struct {
    int mode, theme, playing, over, day; float left, t, total, gone;    /* total, gone: points in the city, eaten by the player */
    int count[N_MODELS];                /* eaten by the player this round */
    int feed_a, feed_b; float feed_t;   /* who ate whom, for the message line */
    int alive, shake_big; float level_up, hurt;
    int combo, best_combo, grabbed, powers, rivals, n_loose; float combo_t, grav, bonus, bonus_t;  /* powers, rivals: settings; bonus: seconds just won */
    int want, want_n, want_have, lists; float want_t;                       /* HUNT: which model, how many, lists done */
    int night, stage, coins, giants, calm, mark, bombs; float base, mark_t, end;      /* stage: of the journey; coins, giants, bombs: eaten; calm: steps until a bomb hurts again; mark: the landmark; base: the score it started with; mark_t: when the landmark went; end: the finale is running */
} g;

/* hole radius by level, and the points each level takes */
#define LEVELS 13
static const float LEVEL_R[LEVELS] = { 1.15f, 1.6f, 2.2f, 2.9f, 3.7f, 4.7f, 5.8f, 6.9f, 8.1f, 9.4f, 10.8f, 12.3f, 14.f };
static const int LEVEL_P[LEVELS] = { 0, 6, 18, 42, 84, 150, 250, 390, 580, 830, 1150, 1560, 2100 };

static uint32_t rand32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rnd(void) { return (float)(rand32() >> 8) * (1.f / 16777216.f); }
static float span(float a, float b) { return a + (b - a) * rnd(); }
static int   pick(int n) { return (int)(rnd() * (float)n) % n; }

static const char *const POWER_NAME[N_POWERS] = { "MAGNET", "TURBO", "GIANT", "FREEZE" };
static const uint32_t POWER_C[N_POWERS] = { 0xff4f6d, 0xffc41e, 0x57d65a, 0x5fd8ff };
static const uint32_t CAR_C[8] = { 0xff5a5f, 0x3b9bff, 0xffc93c, 0xffffff, 0x57d08a, 0x5b6480, 0xff9a3c, 0xb98cff };
static const uint32_t WALL_C[N_CITIES][6] = {
    { 0xffe3c2, 0xffc9b0, 0xcfe6ff, 0xfff3c4, 0xd9f2d0, 0xf3d6f0 }, { 0xffd0c2, 0xfff0b8, 0xb8f0e6, 0xffffff, 0xffc6dc, 0xc9e4ff },
    { 0xffd9c9, 0xe8d3bd, 0xd5e6f7, 0xffe9c4, 0xf5c9c9, 0xdfe6f2 }, { 0xc8b8ff, 0xffb0e4, 0xa8e8ff, 0xb8c0ff, 0xffd0f0, 0x9fd8ff },
    { 0xf0b888, 0xffd3a0, 0xe89a70, 0xfff0d8, 0xf5c890, 0xdfa07a }, { 0xffc0dc, 0xc8f0ff, 0xfff0b0, 0xd8c8ff, 0xc8f5d0, 0xffd8c0 },
    { 0xd8c0f0, 0xb8a8e0, 0xe8c8b0, 0xa8c0d8, 0xd0b0c8, 0xc8d0a8 }, { 0xf0d090, 0xe0b878, 0xd8e0a0, 0xfff0c0, 0xe8a878, 0xc8d890 }, { 0xff9aa8, 0x8fd8ff, 0xffe07a, 0xc8a8ff, 0x9fe8a8, 0xffffff } };
static const uint32_t TALL_C[N_CITIES][5] = {
    { 0xffffff, 0xdfeeff, 0xffe9d5, 0xd3e8e2, 0xf0dcd2 }, { 0xffffff, 0xffe0d0, 0xd0f5f0, 0xfff2c9, 0xe5ecff },
    { 0xffffff, 0xd9e6f7, 0xf0dcd2, 0xe3ecf5, 0xcfdcf0 }, { 0xb8b0ff, 0xff9fe0, 0x9fe4ff, 0xd0a8ff, 0xa8b8ff },
    { 0xf5d0a8, 0xffe8c8, 0xe8a880, 0xf0c090, 0xffffff }, { 0xffffff, 0xffd0e4, 0xd0f0ff, 0xfff4c8, 0xe4d4ff },
    { 0xc0b0e0, 0xa898d0, 0xd8b8a8, 0xb0c0d0, 0xd0c0e8 }, { 0xffffff, 0xe8d8a8, 0xd8e8b0, 0xf0c890, 0xe0f0d0 }, { 0xffb0bc, 0xa8e0ff, 0xffe898, 0xd8c0ff, 0xffffff } };
static const uint32_t LEAF_C[N_CITIES][3] = { { 0x62c04a, 0x7fd257, 0xf2a14a }, { 0x5fcb5a, 0x86dc66, 0x4fbf7a }, { 0xe4f0fb, 0xf5faff, 0xd3e5f6 }, { 0x4fd8b0, 0xb470ff, 0xff70c8 },
    { 0x9fc060, 0xb8d070, 0xe0b050 }, { 0xff5fa0, 0x5fc8ff, 0xffb830 }, { 0xe07a30, 0xc8502e, 0xe8b040 }, { 0x3fae4a, 0x5fc84a, 0x8fdc5a }, { 0x6fd060, 0xff8fb0, 0xffc84a } };
/* who lives where: the giants of each place, and its landmark */
static const uint8_t LOCALS[N_CITIES][3] = { { M_BONEMAN, M_ROBOT, M_DUCK }, { M_CRAB, M_DUCK, M_ELEPHANT }, { M_SNOWGIANT, M_BONEMAN, M_SNOWGIANT }, { M_ROBOT, M_BONEMAN, M_ROBOT }, { M_CACTUSMAN, M_BONEMAN, M_CACTUSMAN }, { M_GINGERMAN, M_DUCK, M_GINGERMAN }, { M_BONEMAN, M_PUMPKING, M_BONEMAN }, { M_REX, M_LONGNECK, M_REX }, { M_ELEPHANT, M_DUCK, M_ROBOT } };
static const uint8_t MARK[N_CITIES] = { M_CLOCK, M_KRAKEN, M_YETI, M_MECHA, M_MESA, M_CASTLE, M_BONEKING, M_VOLCANO, M_BIGTOP };
static int giant(int m) { return m >= M_BONEMAN && m <= M_ELEPHANT; }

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
static float mid_of(int m) { return MODEL[m].h * .5f; }
static int   rolls(int m) { return m == M_BALL || m == M_TUMBLE || m == M_GUMDROP; }
static int   squat(int m) { return MODEL[m].need > 3 && foot(m) > mid_of(m) * 1.2f; }        /* too wide to go over */
static int   walker(int m) { return m == M_PERSON || m == M_DOG || (m >= M_BONES && m <= M_RAPTOR); }
/* how much room it takes on the ground: a fallen one lies as long as it was tall */
static float foot_of(const obj_t *o) { float f = foot(o->model); return o->free ? lerpf(f, maxf(f, mid_of(o->model)), fabs_(sine(o->tilt))) : f; }
static int put(int m, float x, float z, float yaw, uint32_t paint)
{
    obj_t *o;
    if (n_ob == MAXOBJ || x < .5f || z < .5f || x > MAP - .5f || z > MAP - .5f) return -1;
    o = &ob[n_ob];
    *o = (obj_t){ .x = x, .z = z, .yaw = yaw, .lx = 1, .paint = paint, .model = (uint8_t)m, .state = STILL, .edge = foot(m) };
    link_obj(n_ob);
    g.total += (float)MODEL[m].pts;
    return n_ob++;
}
static int alone(int mode) { return mode != BATTLE; }       /* no table of who is biggest */
static uint32_t car_c(void) { return CAR_C[pick(8)]; }
static uint32_t wall_c(void) { return WALL_C[g.theme][pick(6)]; }
static uint32_t shirt(void) { static const uint32_t c[8] = { 0xff5a5f, 0x3b9bff, 0xffc93c, 0x57d08a, 0xff8fd0, 0xffffff, 0xb98cff, 0xff9a3c }; return c[pick(8)]; }
static void tree(float x, float z)
{
    int m;
    switch (g.theme) {
    case BEACH: m = pick(4) ? M_PALM : M_TREE; break; case SNOW: m = M_PINE; break;
    case CANYON: m = pick(3) ? M_CACTUS : M_BOULDER; if (m == M_BOULDER) { put(m, x, z, span(0, 6), 0xd89a6a); return; } break;
    case SWEETS: m = pick(4) ? M_LOLLY : M_TREE; if (m == M_LOLLY) { put(m, x, z, span(-.4f, .4f), LEAF_C[SWEETS][pick(3)]); return; } put(m, x, z, 0, 0xffa8d0); return;
    case SPOOKY: m = pick(5) < 3 ? M_DEADTREE : M_TREE; break;
    case JUNGLE: m = pick(8); m = m < 3 ? M_FERN : m < 6 ? M_PALM : M_TREE; break;
    default: m = pick(5) ? M_TREE : M_PINE; }
    put(m, x, z, span(0, 6), LEAF_C[g.theme][pick(3)]);
}
static void odds(float x, float z)          /* something small */
{
    static const uint8_t T[N_CITIES][8] = {
        { M_BIN, M_FLOWERS, M_HYDRANT, M_CONE, M_BUSH, M_CRATE, M_SCOOTER, M_BALL }, { M_BALL, M_CRATE, M_BUSH, M_BIN, M_SIGN, M_BARREL, M_FLOWERS, M_SCOOTER },
        { M_SNOWMAN, M_GIFT, M_BIN, M_GIFT, M_CRATE, M_SNOWMAN, M_SIGN, M_CONE }, { M_BARREL, M_CRATE, M_SCOOTER, M_BIN, M_CONE, M_FLOWERS, M_BARREL, M_SIGN },
        { M_BARREL, M_HAY, M_CRATE, M_TUMBLE, M_BARREL, M_SIGN, M_HAY, M_TUMBLE }, { M_GUMDROP, M_GUMDROP, M_GIFT, M_FLOWERS, M_GUMDROP, M_BALL, M_CANE, M_GIFT },
        { M_PUMPKIN, M_GRAVE, M_PUMPKIN, M_BARREL, M_CRATE, M_PUMPKIN, M_GRAVE, M_BUSH }, { M_FERN, M_EGG, M_FERN, M_CRATE, M_BUSH, M_BARREL, M_FERN, M_EGG },
        { M_POPCORN, M_BALL, M_GIFT, M_BIN, M_POPCORN, M_FLOWERS, M_BALL, M_SCOOTER } };
    int m = T[g.theme][pick(8)];
    put(m, x, z, m == M_SIGN || m == M_BIN || m == M_CANE || m == M_GRAVE ? 0 : span(-.5f, .5f), m == M_EGG ? LEAF_C[SWEETS][pick(3)] : shirt());
}
static int lamp_kind(void) { return g.theme == SWEETS ? M_CANE : M_LAMP; }
static const uint32_t DOG_C[4] = { 0xd9a062, 0xffffff, 0x8a6a5a, 0xf0c890 };
static int folk(void)                       /* who is out for a walk */
{
    int q = pick(100); if (g.mode == MONSTERS && g.playing && q < 70) return q < 50 ? M_BONES : M_GHOST;
    switch (g.theme) { case SPOOKY: return q < 44 ? M_BONES : q < 64 ? M_GHOST : M_PERSON; case JUNGLE: return q < 34 ? M_RAPTOR : M_PERSON; case SNOW: return q < 28 ? M_PENGUIN : M_PERSON; default: return q < 3 ? M_BONES : M_PERSON; }
}
static void person(float x, float z)
{
    put(folk(), x, z, span(0, 6), shirt());
    if (!pick(9)) put(M_DOG, x + 1.1f, z + .3f, span(0, 6), DOG_C[pick(4)]);
}

static void lot_home(float x, float z)
{
    int m = g.theme == SNOW ? (pick(3) ? M_CABIN : M_HOUSE) : g.theme == CANYON ? (pick(4) ? M_ADOBE : M_HOUSE) : g.theme == SWEETS ? (pick(4) ? M_GINGER : M_VILLA) : g.theme == SPOOKY ? (pick(3) ? M_HAUNTED : M_VILLA) : g.theme == JUNGLE ? (pick(4) ? M_HUT : M_CABIN) : pick(3) ? M_HOUSE : M_VILLA, s = pick(2) ? 1 : -1;
    put(m, x - s * 1.2f, z - 1.6f, 0, wall_c());
    if (g.theme == JUNGLE) { put(M_HUT, x + s * 5.f, z + 2.2f, 0, 0); for (int k = 0; k < 5; k++) tree(x - s * (6.4f - (float)(k & 1)), z - 6 + (float)k * 2.6f); put(M_EGG, x + s * 1.2f, z + 5.4f, 0, LEAF_C[SWEETS][pick(3)]); odds(x - s * 2.f, z + 5.8f); person(x, z + 6.8f); return; }
    if (g.theme == SPOOKY) for (int k = 0; k < 3; k++) put(M_PUMPKIN, x - 2.4f + (float)k * 1.5f, z + 5.4f + rnd(), span(-.4f, .4f), 0);
    tree(x + s * 6.f, z - 5.6f); tree(x + s * 6.2f, z + 1.4f + rnd());
    put(g.theme == SNOW ? M_FENCE : pick(2) ? M_HEDGE : M_FENCE, x - 4.9f, z + 6.8f, 0, 0xffffff);
    put(M_FENCE, x + 4.9f, z + 6.8f, 0, 0xffffff);
    put(M_MAIL, x + 1.9f, z + 6.9f, 0, 0xffffff); if (!pick(4)) put(M_DOG, x + s * 4.2f, z + 5.4f, span(0, 6), DOG_C[pick(4)]);
    odds(x - s * 5.8f, z + 4.4f); if (pick(2)) put(M_BUSH, x + s * 3.6f, z + 4.2f, 0, 0xffffff);
    if (!pick(3)) person(x, z + 5);
}
static void lot_shop(float x, float z)
{
    int m = g.theme == NEON ? (pick(3) ? M_ARCADE : M_SHOP) : g.theme == CANYON ? (pick(3) ? M_SALOON : M_SHOP) : g.theme == SWEETS ? (pick(3) ? M_DONUT : M_CAFE) : g.theme == JUNGLE ? M_HUT : g.theme == FAIR ? (pick(3) ? M_DONUT : M_CAFE) : pick(2) ? M_SHOP : M_CAFE;
    if (g.theme == JUNGLE) { put(M_CAMP, x - 5, z - 4, .3f, shirt()); put(M_CAMP, x + 5, z - 3.6f, -.3f, shirt()); put(M_WAGON, x + 5.4f, z + 2, .4f, 0); }
    put(m, x, z - 2.8f, 0, wall_c());
    for (int k = 0; k < 2; k++) put(M_TABLE, x - 4.6f + (float)k * 9.f, z + 4.4f + rnd(), 0, shirt());
    put(M_BIN, x - 6.9f, z + 2.4f, 0, 0); odds(x + 6.8f, z + 6.6f); odds(x - 6.6f, z + 6.8f); put(M_FLOWERS, x + .4f, z + 2.3f, 0, 0);
    person(x + span(-2, 2), z + 5.5f); if (pick(2)) person(x + span(-6, 6), z + 6.9f);
}
static void lot_tall(float x, float z, int rich)
{
    int m = g.theme == NEON ? (rich ? (pick(2) ? M_SKY : M_NEON) : pick(2) ? M_NEON : M_BRICK) : rich ? (pick(2) ? M_TOWER : M_SKY) : pick(3) == 0 ? M_OFFICE : pick(2) ? M_BRICK : M_APART;
    if (g.theme == CANYON) m = rich ? (pick(2) ? M_OFFICE : M_BRICK) : pick(3) ? M_BRICK : M_APART;
    if (g.theme == SWEETS) m = rich ? (pick(3) ? M_GUMBALL : M_CAKE) : pick(3) ? M_CAKE : M_APART;
    if (g.theme == SPOOKY) m = rich ? (pick(3) ? M_BRICK : M_OFFICE) : pick(3) ? M_BRICK : M_APART;
    if (g.theme == JUNGLE) m = pick(3) ? M_TEMPLE : M_TANK;
    if (g.theme == FAIR && pick(5) < 2) m = pick(2) ? M_CAROUSEL : M_HELTER;
    put(m, x, z - .8f, 0, m == M_CAROUSEL ? shirt() : TALL_C[g.theme][pick(5)]);
    for (int k = 0; k < 2; k++) put(g.theme == SWEETS ? M_GUMDROP : g.theme == SPOOKY ? M_PUMPKIN : g.theme == JUNGLE ? M_FERN : M_BUSH, x - 3.f + (float)k * 6.f, z + 6.7f, 0, 0xff7fb8);
    put(M_BENCH, x, z + 6.8f, 0, 0); odds(x - 7.f, z + 6.6f); odds(x + 7.1f, z + 6.4f); if (pick(2)) person(x + span(-2, 2), z + 7.6f);
}
static void lot_park(float x, float z)
{
    static const float T[6][2] = { { -5, -5 }, { 5.4f, -4.4f }, { -5.6f, 3.8f }, { 4.6f, 5.2f }, { 0, -6.2f }, { 6.6f, .4f } };
    for (int k = 0; k < 6; k++) if (k < 4 || pick(2)) tree(x + T[k][0] + span(-.7f, .7f), z + T[k][1] + span(-.7f, .7f));
    {   /* a park's one big thing */
        int q = pick(5);
        if (g.theme == SPOOKY && q < 4) { put(M_CRYPT, x, z - 3.6f, 0, 0); for (int k = 0; k < 8; k++) put(M_GRAVE, x - 3.9f + (float)(k & 3) * 2.6f, z + 2.6f + (float)(k >> 2) * 2.6f, span(-.12f, .12f), 0); person(x + 5.6f, z + 2.6f); put(M_PUMPKIN, x - 5.8f, z + 6.4f, .3f, 0); return; }
        if (g.theme == JUNGLE && q < 4) { put(q & 1 ? M_CAMP : M_BOULDER, x - 2.6f, z - 1.4f, .3f, q & 1 ? shirt() : 0xa8a890); for (int k = 0; k < 4; k++) put(M_EGG, x + 1.4f + (float)(k & 1) * 2.f, z - .6f + (float)(k >> 1) * 2.f, 0, LEAF_C[SWEETS][k % 3]); for (int k = 0; k < 4; k++) put(M_FERN, x - 4.4f + (float)k * 2.7f, z + 4.8f + rnd(), span(0, 6), 0); person(x + 3, z + 3.6f); return; }
        if (g.theme == FAIR && q < 4) { put(q & 1 ? M_CAROUSEL : M_HELTER, x + .2f, z - 1.f, 0, shirt()); put(M_POPCORN, x - 4.f, z + 5.4f, 0, 0); put(M_POPCORN, x + 3.6f, z + 5.6f, 0, 0); for (int k = 0; k < 3; k++) person(x - 2 + (float)k * 2.f, z + 5.8f + rnd()); return; }
        if (g.theme == CANYON && q < 3) { put(M_WAGON, x + .4f, z - .2f, span(-.6f, .6f), 0); for (int k = 0; k < 3; k++) put(k & 1 ? M_TUMBLE : M_HAY, x - 3.f + (float)k * 2.6f, z + 4.6f, 0, 0); person(x + 3, z + 2.4f); return; }
        if (g.theme == SWEETS && q < 3) { put(M_CUPCAKE, x + .4f, z - .4f, 0, shirt()); for (int k = 0; k < 4; k++) put(M_GUMDROP, x - 4.f + (float)k * 2.5f, z + 4.8f, 0, shirt()); person(x + 3.6f, z + 2.6f); return; }
        if (q == 0) { put(M_BALLOON, x, z - .4f, span(0, 1), shirt()); person(x + 2.6f, z + 3.4f); person(x - 2.4f, z + 3.f); odds(x - 1.2f, z + 6.4f); return; }
        if (q == 1) { put(M_SLIDE, x - 1.4f, z, 0, shirt()); put(M_BALL, x + 1.8f, z + 1.4f, 0, 0); put(M_BENCH, x + 2.6f, z - 1.6f, 0, 0); person(x + .8f, z + 3.4f); person(x + 3, z + 2.4f); odds(x - 1.2f, z + 6.4f); return; }
        if (q == 2 && g.theme != SNOW) { put(M_POOL, x, z - .4f, 0, shirt()); person(x - 2, z + 3.4f); person(x + 2.4f, z + 3.2f); put(M_BALL, x + 4.4f, z + 2.4f, 0, 0); odds(x - 1.2f, z + 6.4f); return; }
    }
    put(M_BENCH, x - 1.6f, z + 1.f, 0, 0); put(M_BUSH, x + 1.6f, z - 1.8f, 0, 0); put(M_FLOWERS, x + 1.2f, z + 1.4f, 0, 0); put(M_FLOWERS, x - 2.2f, z - 2.4f, 0, 0);
    odds(x - 1.2f, z + 6.4f); person(x + .6f, z + 3.6f); if (pick(2)) person(x - 3, z - .6f);
}
static void lot_cars(float x, float z)
{
    for (int s = 0; s < 2; s++) for (int k = 0; k < 5; k++)
        if (pick(10) < 7) { int v = !pick(4); put(v || g.theme == JUNGLE ? M_VAN : M_CAR, x - 5.9f + (float)k * 2.95f, z + (s ? 4.9f : -4.9f), s ? PI : 0, car_c()); }
    odds(x - 7.4f, z); put(lamp_kind(), x + 7.5f, z - .5f, -PI / 2, 0); put(M_CONE, x + 1.f, z + .4f, 0, 0); if (pick(2)) person(x + 3.f, z);
}
static void lot_square(float x, float z)
{
    put(g.theme == SWEETS && pick(2) ? M_CUPCAKE : g.theme == FAIR && pick(3) ? M_BALLOON : g.theme != SNOW && g.theme != CANYON && pick(2) ? M_FOUNTAIN : M_STATUE, x, z - 1.f, 0, shirt());
    for (int k = 0; k < 2; k++) { float s = k ? 5.4f : -5.4f; put(M_BENCH, x + s, z - 1, k ? -PI / 2 : PI / 2, 0); put(M_FLOWERS, x + s, z + 4.6f, 0, 0); put(lamp_kind(), x + s * 1.2f, z - 6.4f, 0, 0); }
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
    if (land == 1) {                        /* the landmark, with something small all round it */
        static const uint8_t R[N_CITIES][2] = { { M_FLOWERS, M_BENCH }, { M_BALL, M_TABLE }, { M_GIFT, M_SNOWMAN }, { M_BARREL, M_CONE }, { M_TUMBLE, M_CACTUS }, { M_GUMDROP, M_CANE }, { M_PUMPKIN, M_GRAVE }, { M_FERN, M_EGG }, { M_POPCORN, M_BALL } };
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = g.theme == BEACH ? G_SAND : g.theme == CANYON || g.theme == JUNGLE || g.theme == SPOOKY ? G_GRASS : G_PLAZA;
        g.mark = put(MARK[g.theme], cx, cz - 1, 0, 0xffffff);
        for (int k = 0; k < 16; k++) { float a = ((float)k + .5f) * PI / 8; put(R[g.theme][k & 1], cx + cosine(a) * 13.2f, cz - .6f + sine(a) * 12.9f, 0, shirt()); if (k < 9) person(cx + span(-14, 14), cz + 14.6f + rnd() * .8f); }
        for (int k = 0; k < 4; k++) tree(cx + (k & 1 ? 14.2f : -14.2f), cz + (k & 2 ? 13.8f : -13.8f));
        return;
    }
    if (land == 2 && g.theme == SPOOKY) {   /* the old graveyard */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = G_GRASS;
        put(M_HAUNTED, cx - 7.4f, cz - 8.4f, 0, wall_c()); put(M_CRYPT, cx + 7.4f, cz - 8.6f, 0, 0);
        for (int k = 0; k < 24; k++) put(M_GRAVE, cx - 12.4f + (float)(k & 7) * 3.5f, cz + (float)(k >> 3) * 4.2f, span(-.14f, .14f), 0);
        for (int k = 0; k < 7; k++) { put(k & 1 ? M_DEADTREE : M_PUMPKIN, cx - 13.2f + (float)k * 4.4f, cz + 13.2f, span(0, 6), 0); person(cx + span(-13, 13), cz + 2.f + (float)(k % 3) * 4.2f); }
        return;
    }
    if (land == 2 && g.theme == JUNGLE) {   /* the camp by the nests */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = G_SAND;
        for (int k = 0; k < 6; k++) put(M_CAMP, cx - 11.4f + (float)(k % 3) * 5.f, cz - 10.6f + (float)(k / 3) * 6.f, span(-.3f, .3f), shirt()); put(M_TANK, cx + 9, cz - 9, 0, 0); put(M_TRUCK, cx + 9.4f, cz + .6f, 1.4f, 0xffc93c);
        for (int k = 0; k < 12; k++) put(M_EGG, cx - 11.f + (float)(k % 6) * 3.1f, cz + 6.4f + (float)(k / 6) * 3.6f, 0, LEAF_C[SWEETS][k % 3]); for (int k = 0; k < 9; k++) { put(M_FERN, cx - 13.4f + (float)k * 3.3f, cz + 13.6f, span(0, 6), 0); if (k & 1) person(cx + span(-12, 12), cz + 2.6f); }
        return;
    }
    if (land == 2) {                        /* the fair */
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = G_PLAZA;
        put(M_WHEEL, cx, cz - 7, 0, 0);
        for (int k = 0; k < 4; k++) { put(g.theme == FAIR ? M_POPCORN : M_KIOSK, cx - 11.4f + (float)k * 7.6f, cz + 4, 0, shirt()); put(M_TABLE, cx - 11.f + (float)k * 7.4f, cz + 10.4f, 0, shirt()); person(cx + span(-13, 13), cz + 7); person(cx + span(-13, 13), cz + 13.6f); }
        for (int k = 0; k < 2; k++) { put(lamp_kind(), cx + (k ? 13.f : -13.f), cz - 12, 0, 0); put(M_FLOWERS, cx + (k ? 9.f : -9.f), cz + .4f, 0, 0); tree(cx + (k ? 13.f : -13.f), cz - 5); }
        return;
    }
    if (land == 3 && (g.theme == DOWNTOWN || g.theme == NEON)) {
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = G_GRASS;
        put(M_STADIUM, cx, cz, 0, 0); for (int k = 0; k < 6; k++) { person(cx - 13 + (float)k * 5.2f, cz + 14.2f); if (k & 1) put(M_FLOWERS, cx - 12 + (float)k * 5, cz - 14.4f, 0, 0); if (k < 4) tree(cx + (k & 1 ? 14.f : -14.f), cz + (k & 2 ? 13.6f : -13.6f)); }
        return;
    }
    if (land == 3) {                        /* the second biggest thing there is */
        static const uint8_t T[N_CITIES] = { 0, M_LIGHTHOUSE, M_XMAS, 0, M_WINDMILL, M_GUMBALL, M_HAUNTED, M_TEMPLE, M_CAROUSEL };
        for (int k = 0; k < 4; k++) mat[bz][bx][k] = g.theme == BEACH ? G_SAND : g.theme == FAIR || g.theme == SNOW ? G_PLAZA : G_GRASS;
        put(T[g.theme], cx, cz - 2, 0, 0xffffff); if (g.theme == CANYON) { put(M_TANK, cx + 6.4f, cz + 3, 0, 0); for (int k = 0; k < 4; k++) put(M_HAY, cx - 5.4f + (float)k * 2.4f, cz + 4.4f, 0, 0); }
        if (g.theme == FAIR) for (int k = 0; k < 2; k++) put(M_HELTER, cx + (k ? 9.f : -9.f), cz + 7, 0, 0); if (g.theme == SNOW) for (int k = 0; k < 8; k++) put(M_GIFT, cx - 7 + (float)k * 2.f, cz + 5.6f + rnd(), span(0, 1), shirt());
        for (int k = 0; k < 9; k++) { float a = (float)k * 2 * PI / 9 + .3f; tree(cx + cosine(a) * 12.6f, cz + sine(a) * 12.6f); if (k & 1) put(M_BENCH, cx + cosine(a) * 10.f, cz + sine(a) * 10.f, 0, 0); else person(cx + cosine(a) * 10, cz + sine(a) * 10); }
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
    ob[o].state = MOVE; mo[n_mo++] = (mover_t){ .o = (int16_t)o, .dir = (uint8_t)dir, .walks = giant(m) ? 2 : (uint8_t)walker(m), .speed = speed, .pace = speed };
}
/* dir: 0 right, 1 down, 2 left, 3 up; cars keep right */
static const float DX[4] = { 1, 0, -1, 0 }, DZ[4] = { 0, 1, 0, -1 };
/* ---- what the twists add ---- */
/* A place on a road, so far from the player: v 0 runs right, 1 down. */
static int road_near(float least, float most, float *x, float *z)
{
    float px = ho[0].x, pz = ho[0].z; int v = 0;
    for (int t = 0; t < 40; t++) { float mid = (float)pick(NB + 1) * BLOCK + 4, s = span(10, MAP - 10), d; v = pick(2); *x = v ? mid : s; *z = v ? s : mid; d = root((*x - px) * (*x - px) + (*z - pz) * (*z - pz)); if (d >= least && d <= most) break; }
    return v;
}
static float giant_pace(int m) { return m == M_LONGNECK ? 2.6f : m == M_REX ? 4.6f : m == M_ELEPHANT || m == M_SNOWGIANT ? 2.9f : 3.4f; }
static void add_giant(int m, float least, float most) { float x, z; int v = road_near(least, most, &x, &z); add_mover(m, x, z, v ? (pick(2) ? 1 : 3) : pick(2) ? 0 : 2, giant_pace(m) * span(.88f, 1.12f), shirt()); }
/* For each giant that is gone another marches in, from just out of sight. */
static void march_in(void)
{
    for (int i = 0; i < n_mo; i++) { mover_t *m = &mo[i]; obj_t *o = &ob[m->o]; float x, z; int v, k = o->model;
        if (m->walks != 2 || o->state != GONE) continue;
        v = road_near(ho[0].r * 3.4f + 16, ho[0].r * 5 + 55, &x, &z);
        *o = (obj_t){ .x = x, .z = z, .lx = 1, .paint = shirt(), .model = (uint8_t)k, .state = MOVE, .edge = foot(k), .cell = 0 }; link_obj(m->o);
        m->dir = v ? (z < ho[0].z ? 1 : 3) : x < ho[0].x ? 0 : 2; m->speed = m->pace; m->scare = m->wait = 0; return; }
}
static int lies_free(float x, float z, float r)
{
    int cx = clampi((int)(x * .125f), 1, CELLS - 2), cz = clampi((int)(z * .125f), 1, CELLS - 2);
    for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) for (int i = head[(cz + b) * CELLS + cx + a]; i >= 0; i = ob[i].next) if (fabs_(ob[i].x - x) < MODEL[ob[i].model].hx + r && fabs_(ob[i].z - z) < MODEL[ob[i].model].hz + r && ob[i].state == STILL) return 0;
    return 1;
}
/* Trails of coins along the lanes, now and then with a chest at the end. */
static void lay_coins(void)
{
    for (int t = 0, n = 0; t < 90 && n < 330 && n_ob < MAXOBJ - 20; t++) {
        float x, z, side = pick(2) ? 1.75f : -1.75f, step = pick(2) ? 2.5f : -2.5f; int v = road_near(6, t < 8 ? 45 : 400, &x, &z), c = 6 + pick(8), k = 0;
        for (; k < c; k++) { float at = (float)k * step, X = x + (v ? side : at), Z = z + (v ? at : side); if (!lies_free(X, Z, .8f)) break; if (put(M_COIN, X, Z, 0, 0) < 0) break; n++; }
        if (k > 7 && pick(3)) { float at = ((float)k + .4f) * step, X = x + (v ? side : at), Z = z + (v ? at : side); if (lies_free(X, Z, 1.2f)) put(M_CHEST, X, Z, 0, 0); }
    }
}
/* Small bombs in the street, and big ones beside it, which take a bigger hole. */
static void lay_bombs(void) { for (int t = 0; t < 130; t++) { float x, z, off; int big = t % 3 == 0, v = road_near(big ? 20 : 9, t < 24 ? 60 : 400, &x, &z); off = (pick(2) ? 1.f : -1.f) * (big ? 6.2f : span(.6f, 2.6f)); if (v) x += off; else z += off; if (lies_free(x, z, big ? 2.f : 1)) put(big ? M_BIGBOMB : M_BOMB, x, z, 0, 0); } }
static int bomb(int m) { return m == M_BOMB || m == M_BIGBOMB; }
static int minds(int m, float r) { return m == M_BOMB ? r < 3.4f : m == M_BIGBOMB && r < 13; }          /* a wide enough hole does not even burp */
static void build_city(int theme, uint32_t seed)
{
    rng = seed ? seed : 1; for (int i = 0; i < 8; i++) rand32();
    n_ob = n_mo = 0; g.theme = theme; g.total = 0; g.grav = g.mode == FLOATY && g.playing ? .16f : 1; g.mark = -1; g.night = theme == NEON || theme == SPOOKY || (g.mode == MONSTERS && g.playing);
    for (int i = 0; i < CELLS * CELLS; i++) head[i] = -1;
    for (int z = 0; z < NB; z++) for (int x = 0; x < NB; x++) block(x, z);
    for (int a = 0; a <= NB; a++) for (int b = 0; b < NB; b++) for (int v = 0; v < 2; v++) {   /* street furniture, one stretch of road at a time */
        float mid = (float)a * BLOCK + 4, s = (float)b * BLOCK + ROAD; int o = pick(6);
        #define ROADSIDE(m, along, off, yaw, c) (v ? put(m, mid + (off), s + (along), (yaw), c) : put(m, s + (along), mid + (off), (yaw) - PI / 2, c))
        int lamp = lamp_kind();
        ROADSIDE(lamp, 5.f, 3.4f, -PI / 2, 0); ROADSIDE(lamp, 25.f, -3.4f, PI / 2, 0);
        if (theme != CANYON) ROADSIDE(M_LIGHT, .6f, -3.3f, PI / 2, 0); else if (pick(2)) ROADSIDE(M_TUMBLE, 9.f, 1.f, 0, 0);
        if (o == 0) ROADSIDE(M_HYDRANT, 14.f, 3.3f, 0, 0);
        if (o == 1) ROADSIDE(M_BIN, 12.f, -3.3f, 0, 0);
        if (o == 2 && !v) put(M_STOP, s + 15, mid - 3.f, 0, 0);
        if (o == 3) for (int k = 0; k < 3; k++) ROADSIDE(M_CONE, 14.f + (float)k * 1.5f, 1.6f, 0, 0);
        if (o == 4 && a && a < NB && !v && !pick(2)) put(M_BILLBOARD, s + 9, mid - 3.1f, 0, 0);
        if (pick(2)) ROADSIDE(M_HYDRANT, 20.f, 3.3f, 0, 0);
    }
    for (int k = 0; k < 30; k++) {
        int v = k & 1, a = pick(NB + 1), d = v ? (pick(2) ? 1 : 3) : (pick(2) ? 0 : 2), m = k < 4 ? M_BUS : k < 7 ? M_TRUCK : k < 11 ? M_VAN : M_CAR;
        if (theme == JUNGLE && m == M_CAR) m = M_VAN; if ((theme == CANYON || theme == JUNGLE) && m == M_BUS) m = M_WAGON; if (g.mode == MONSTERS && g.playing && k > 13) continue;       /* giants need room */
        float mid = (float)a * BLOCK + 4, s = span(12, MAP - 12), side = 1.75f * (v ? (d == 1 ? -1.f : 1.f) : (d == 0 ? 1.f : -1.f));
        add_mover(m, v ? mid + side : s, v ? s : mid + side, d, m == M_BUS || m == M_TRUCK ? 5.f : m == M_WAGON ? 3.2f : span(6, 8.5f), car_c());
    }
    for (int k = 0; k < 50; k++) {
        int v = k & 1, a = pick(NB + 1), d = v ? (pick(2) ? 1 : 3) : (pick(2) ? 0 : 2); float mid = (float)a * BLOCK + 4 + (pick(2) ? 3.f : -3.f), s = span(6, MAP - 6);
        { int m = k % 8 == 5 ? M_DOG : folk();
          add_mover(m, v ? mid : s, v ? s : mid, d, m == M_DOG ? span(1.8f, 2.8f) : span(1.1f, 1.9f), m == M_DOG ? DOG_C[pick(4)] : shirt()); }
    }
}

/* ---- effects ---- */
static void puff(float x, float z, float r, int n, uint32_t c)
{
    for (int k = 0; k < n; k++) { float a = span(0, 2 * PI); bits[bit_at] = (bit_t){ x + cosine(a) * r, .3f, z + sine(a) * r, cosine(a) * r * span(.4f, 1.6f), span(3, 6) * (1 + r * .15f), sine(a) * r * span(.4f, 1.6f), 0, span(.35f, .6f), r * span(.08f, .17f) + .08f, c }; bit_at = (bit_at + 1) % 48; }
}

/* ---- holes ---- */
static float speed_of(const hole_t *h) { return (6.4f + h->r * .95f) * (h->power == TURBO ? 1.5f : 1); }
static int level_for(float score) { int l = 0; while (l + 1 < LEVELS && score >= (float)LEVEL_P[l + 1]) l++; return l; }
static void give(int i, float pts)
{
    hole_t *h = &ho[i]; int l;
    h->score += pts; l = level_for(h->score);
    if (l > h->level) { h->level = l; h->grow = 1; if (!i && g.t > 0) g.level_up = 1.6f; }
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
    h->x = clampf(bx, 5, MAP - 5); h->z = clampf(bz, 5, MAP - 5); h->vx = h->vz = h->dx = h->dz = 0; h->alive = 1; h->dying = 0; h->back = 0; h->tgt = h->prey = -1; h->think = rnd() * .3f; h->r = .1f; h->boost = 1.5f; h->power = -1; h->power_t = 0;
}
static void eat_hole(int a, int b)              /* a eats b */
{
    hole_t *h = &ho[a], *v = &ho[b];
    v->alive = 0; v->dying = 1; v->by = a; v->back = g.mode == BATTLE && g.playing && g.left <= FINALE ? 1e6f : 3.2f; h->kills++;
    give(a, 20 + v->score * .3f);
    v->score = (float)(int)(v->score * .75f); v->level = level_for(v->score);
    g.feed_a = a; g.feed_b = b; g.feed_t = 3; g.alive--;
    if (!a && g.playing) { pop[pop_at] = (pop_t){ v->x, v->z, 0, (int)(20 + v->score * .4f), 2 }; pop_at = (pop_at + 1) % 8; }
    if (!b) g.hurt = 1;
    puff(v->x, v->z, h->r * .8f, 14, 0xffffff);
}
static void win_time(float s) { float was = g.left; g.left = minf((float)RULE[g.mode].most, g.left + s); g.bonus = (g.bonus_t > .8f ? g.bonus : 0) + g.left - was; g.bonus_t = 1.2f; }
static void next_want(void);
static void jolt(float x, float z, float reach, float hit, int except);
static void swallow(int i)
{
    obj_t *o = &ob[i]; int pts = MODEL[o->model].pts, big = MODEL[o->model].need > 5; hole_t *h = &ho[o->hole];
    if (o->touched == 2) return;
    if (minds(o->model, h->r) && !o->hole && g.playing) {       /* a bomb: it costs time, points and the combo, but never twice in a moment */
        int was = (int)h->score; o->touched = 2; g.bombs++; g.combo = 0; g.combo_t = 0; puff(h->x, h->z, h->r + .6f, 14, 0xffa03c); g.shake_big = 12; g.hurt = .6f; if (g.n_loose < 24) jolt(h->x, h->z, h->r + 9, 2.4f, i);
        if (g.calm) return;
        g.calm = 60; give(0, h->score * -.14f); { float t = o->model == M_BOMB ? 4 : 7; if (t > g.left) t = g.left; g.left -= t; g.bonus = -t; g.bonus_t = 1.2f; }
        pop[pop_at] = (pop_t){ h->x, h->z, 0, (int)h->score - was - 1, 3 }; pop_at = (pop_at + 1) % 8; return;
    }
    o->touched = 2; give(o->hole, (float)pts); h->eaten++;
    if (!o->hole && g.playing) {
        pop_t *p = &pop[(pop_at + 7) % 8]; if (!pts) return;
        g.gone += (float)pts; g.count[o->model]++;
        g.combo++; g.combo_t = 1.1f; g.best_combo = maxi(g.best_combo, g.combo);
        if (g.combo >= 10 && g.combo % 10 == 0) give(0, (float)mini(10, g.combo / 10));        /* a long run is worth a little more */
        g.coins += o->model == M_COIN ? 1 : o->model == M_CHEST ? 10 : 0;
        if (giant(o->model)) { g.giants++; if (g.mode == MONSTERS) win_time(6 / (1 + .16f * (float)g.giants)); }
        if (i == g.mark && g.mode == ULTIMATE && !g.end) { g.mark_t = g.t; g.end = 3.6f; g.shake_big = 14; }
        if (g.mode == RUSH) win_time((.6f + .2f * minf(4, root((float)pts))) * 60 / (60 + g.t * (1 + g.t / 60)));
        if (g.mode == HUNT && o->model == g.want && ++g.want_have >= g.want_n) { g.lists++; give(0, 5 + 3 * (float)g.lists); win_time(14 / (1 + .25f * (float)g.lists)); next_want(); }
        if (p->t < .22f && !big && !p->big && p->pts) { p->pts += pts; p->t = minf(p->t, .06f); }        /* small bites add up into one number */
        else { pop[pop_at] = (pop_t){ h->x + span(-.3f, .3f) * h->r, h->z, 0, pts, big }; pop_at = (pop_at + 1) % 8; }
    }
    if (big && g.n_loose < 24) jolt(h->x, h->z, h->r + 7, 1.6f + MODEL[o->model].need * .14f, i);
    if (big) { puff(h->x, h->z, h->r, 10, mixhex(o->paint ? o->paint : 0xffffff, 0xffffff, .4f)); if (!o->hole) g.shake_big = 10; }
}


/* ---- bodies ----
 * Standing things rock and topple about the edge of their base like a real block: pushed less
 * than half their width they fall back, more and they go over. Once free they fly, slide, roll
 * and bounce as boxes (or balls), turning about their middle. (lx, lz) is the way they turn. */
#define MAXLOOSE 36
static void set_free(obj_t *o)                          /* from turning about an edge to about the middle, without a jump */
{
    float f, hc, s, c;
    if (o->free) return;
    f = o->edge; hc = mid_of(o->model); s = sine(o->tilt); c = cosine(o->tilt);
    o->x += o->lx * (f * (1 - c) + hc * s); o->z += o->lz * (f * (1 - c) + hc * s); o->y += f * s + hc * c - hc; o->free = 1;
}
static float rest_y(const obj_t *o)                     /* how high it lies, turned as it is */
{
    float hc = mid_of(o->model); if (rolls(o->model)) return 0;
    return foot(o->model) * fabs_(sine(o->tilt)) + hc * fabs_(cosine(o->tilt)) - hc;
}
static void relink(int i) { int c = cell_of(ob[i].x, ob[i].z); if (c != ob[i].cell) { unlink_obj(i); link_obj(i); } }
static void aim(obj_t *o, float dx, float dz) { float l = root(dx * dx + dz * dz); if (l > .001f) { o->lx = dx / l; o->lz = dz / l; } }
static int  set_loose(int i, float vx, float vy, float vz)
{
    obj_t *o = &ob[i];
    if (o->state == GONE || o->state == FALL || (o->state != LOOSE && g.n_loose >= MAXLOOSE)) return 0;
    if (o->state != LOOSE) { set_free(o); if (fabs_(o->tilt) < .01f) aim(o, vx, vz); o->state = LOOSE; g.n_loose++; }
    o->vx = vx; o->vy = maxf(o->vy, vy); o->vz = vz;
    return 1;
}
/* Something heavy landed: the ground jumps. Light things hop, thin ones rock or go over, people run. */
static void jolt(float x, float z, float reach, float hit, int except)
{
    int c0 = clampi((int)((x - reach) * .125f), 0, CELLS - 1), c1 = clampi((int)((x + reach) * .125f), 0, CELLS - 1), d0 = clampi((int)((z - reach) * .125f), 0, CELLS - 1), d1 = clampi((int)((z + reach) * .125f), 0, CELLS - 1);
    for (int cz = d0; cz <= d1; cz++) for (int cx = c0; cx <= c1; cx++) for (int i = head[cz * CELLS + cx], n; i >= 0; i = n) {
        obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model]; float dx = o->x - x, dz = o->z - z, d = root(dx * dx + dz * dz), k = hit * (1 - d / reach);
        n = o->next;
        if (i == except || k <= 0 || m->need > 3 || (o->state != STILL && o->state != LEAN)) continue;
        if (d > .01f) { dx /= d; dz /= d; } else dx = 1;
        if (m->need < 1.3f && m->h < 2.2f) set_loose(i, dx * k * 1.6f, k * 2.4f, dz * k * 1.6f), o->tv = rnd() < .5f ? k * 1.2f : 0;
        else if (!o->free) { if (o->state == STILL) { o->lx = dx; o->lz = dz; } o->state = LEAN; o->tv += k * (m->h > foot(o->model) * 5 ? .85f : .4f); }
    }
}
static void near_hole(int hi)
{
    int draws = !hi && g.playing && (g.mode == HOLE || g.mode == FLOATY), lift = draws && g.mode == FLOATY;       /* these draw in all that is near, all the time */
    hole_t *h = &ho[hi]; float pull = h->power == MAGNET ? h->r * 1.7f + 4 : lift ? h->r * 1.6f + 3 : draws ? h->r * 1.15f : 0, reach = h->r + maxf(9.f, pull);
    int c0 = clampi((int)((h->x - reach) * .125f), 0, CELLS - 1), c1 = clampi((int)((h->x + reach) * .125f), 0, CELLS - 1), d0 = clampi((int)((h->z - reach) * .125f), 0, CELLS - 1), d1 = clampi((int)((h->z + reach) * .125f), 0, CELLS - 1);
    for (int cz = d0; cz <= d1; cz++) for (int cx = c0; cx <= c1; cx++)
        for (int i = head[cz * CELLS + cx]; i >= 0; i = ob[i].next) {
            obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model]; float dx, dz, d, f;
            if (o->state == FALL) continue;
            dx = h->x - o->x; dz = h->z - o->z; d = root(dx * dx + dz * dz); f = foot_of(o);
            if (d > h->r + f) {
                if (d < h->r + pull && h->r >= m->need && (m->need < 3 || (lift && m->need < h->r * .8f)) && minds(o->model, h->r) == 0 && d > .01f && (!draws || g.n_loose < MAXLOOSE - 6 || o->state == LOOSE) && set_loose(i, o->vx, 0, o->vz)) {      /* the magnet drags it in */
                    float k = (22 + h->r * 5) * STEP; if (rolls(o->model)) aim(o, dx, dz); o->vx = lerpf(o->vx, h->vx * .6f, .06f) + dx / d * k; o->vz = lerpf(o->vz, h->vz * .6f, .06f) + dz / d * k;
                    if (lift) { o->vy = minf(o->vy + 9 * STEP, 1.5f); if (fabs_(o->tv) < .6f) o->tv = i & 1 ? .7f : -.7f; }
                }
                continue;
            }
            if (d > .01f) { dx /= d; dz /= d; } else { dx = 1; dz = 0; }
            if (h->r >= m->need) {
                if (d < h->r * .9f - .1f * minf(f, h->r) || (!o->free && o->tilt > .75f && d < h->r + f * .4f)) {      /* nothing under its middle: down it goes */
                    float push = 1.1f / (1 + m->h * .22f);
                    if (o->state == MOVE || (!o->free && o->tilt < .02f)) { o->lx = dx; o->lz = dz; }
                    if (o->state == LOOSE) g.n_loose--;
                    if (!o->free) { o->vx = h->vx * .35f + o->lx * o->tv * m->h * .2f; o->vz = h->vz * .35f + o->lz * o->tv * m->h * .2f; }
                    set_free(o);
                    o->state = FALL; o->hole = (uint8_t)hi; o->vy = minf(o->vy, 0) - 1.f; o->tv = (o->tv < 0 ? minf(o->tv, -.25f) - push : maxf(o->tv, .25f) + push);
                } else if (d < h->r + f * .4f) {        /* over the edge: its weight tips it in */
                    float over = 1 - clampf((d - h->r * .8f) / (h->r * .2f + f * .4f), 0, 1);
                    if (o->free) { if (o->state != LOOSE) set_loose(i, 0, 0, 0); if (o->state == LOOSE) { o->vx += dx * (6 + 14 * over) * STEP; o->vz += dz * (6 + 14 * over) * STEP; } continue; }
                    if (o->state != LEAN) { o->lx = dx; o->lz = dz; o->state = LEAN; }
                    o->edge = lerpf(o->edge, clampf(d - h->r, 0, f), o->tilt < .02f ? 1 : .2f);
                    o->lx = lerpf(o->lx, dx, .2f); o->lz = lerpf(o->lz, dz, .2f); aim(o, o->lx, o->lz);
                    o->tv += ((1.5f + 9.f * over) * 3 / (1 + m->h * .1f) + 11.f * g.grav / (1 + m->h * .4f) * sine(maxf(0, o->tilt))) * STEP; o->touched = 1;
                    o->x += dx * (1 + 5 * over) * STEP; o->z += dz * (1 + 5 * over) * STEP;
                }
            } else if (!o->free && d < h->r + f * .55f && h->r > m->need * .78f && o->state != MOVE) {   /* nearly big enough: it shudders */
                if (o->state != LEAN) { o->lx = dx; o->lz = dz; o->state = LEAN; }
                if (o->tilt < .3f) { o->tv += (.055f + .02f * sine(g.t * 38) - o->tilt) * 60 * STEP; o->tv *= .8f; o->touched = 1; }
            }
        }
}
static void step_objects(void)
{
    for (int i = 0; i < n_ob; i++) {
        obj_t *o = &ob[i]; const model_t *m = &MODEL[o->model];
        if (o->state == STILL || o->state == MOVE || o->state == GONE) continue;
        if (o->state == LEAN) {
            if (o->touched != 1) {                      /* a rocking block: back below the balance point, over beyond it */
                float f = foot(o->model), hc = mid_of(o->model), R = root(f * f + hc * hc), edge = f / R, pull = 19.f * g.grav / (R + .3f) * STEP;       /* edge: sine of the balance angle */
                o->tv -= pull * (edge * cosine(o->tilt) - root(1 - edge * edge) * sine(o->tilt));
                o->edge += (f - o->edge) * (o->tilt < .02f ? 1 : .1f);
                if (o->tilt <= 0 && o->tv < 0) { o->tilt = 0; o->tv *= -.3f; if (o->tv < .12f + pull) { o->tv = 0; o->state = STILL; for (int k = 0; k < n_mo && !o->free; k++) if (mo[k].o == i) { o->state = MOVE; mo[k].speed = 0; } } }          /* whoever was walking walks on */
                else if (o->tilt >= PI / 2 - .04f) {        /* flat on the ground, and what it lands near feels it */
                    float hit = minf(2.2f, o->tv * m->h * .12f), tv = o->tv;
                    o->tilt = PI / 2; set_free(o); o->y = rest_y(o); if (g.n_loose >= MAXLOOSE) { o->y = rest_y(o); o->tv = o->vx = o->vz = 0; o->state = STILL; relink(i); continue; } o->state = LOOSE; g.n_loose++; o->vx = o->lx * .8f; o->vz = o->lz * .8f; o->vy = minf(2.4f, tv * f * .5f) * .5f; o->tv = 0; relink(i);
                    if (m->h > 1.6f && hit > .3f) { jolt(o->x + o->lx * m->h * .3f, o->z + o->lz * m->h * .3f, 1.4f + m->h * .5f, hit, i); if (g.n_loose < 20) puff(o->x + o->lx * m->h * .3f, o->z + o->lz * m->h * .3f, .5f + m->h * .1f, 3, 0xe8e0d8); }
                    continue;
                }
            }
            o->tilt = clampf(o->tilt + o->tv * STEP, 0, squat(o->model) ? .3f : PI / 2); o->touched = 0;
        } else if (o->state == LOOSE) {
            float low, sp; int ball = rolls(o->model);
            if (o->model == M_TUMBLE && g.theme == CANYON) { o->vx += (2.6f + 1.5f * sine(g.t * .7f + (float)i) - o->vx) * .5f * STEP; }      /* the wind */
            o->vy -= 24 * g.grav * STEP; o->y += o->vy * STEP; o->x += o->vx * STEP; o->z += o->vz * STEP;
            sp = root(o->vx * o->vx + o->vz * o->vz);
            if (o->x < .8f || o->x > MAP - .8f) { o->x = clampf(o->x, .8f, MAP - .8f); o->vx *= -.5f; }
            if (o->z < .8f || o->z > MAP - .8f) { o->z = clampf(o->z, .8f, MAP - .8f); o->vz *= -.5f; }
            if (ball) { if (sp > .05f) aim(o, o->vx, o->vz); o->tv = sp / maxf(.3f, mid_of(o->model)); }
            o->tilt += o->tv * STEP; if (o->tilt > 2 * PI) o->tilt -= 2 * PI; if (o->tilt < -2 * PI) o->tilt += 2 * PI;
            low = rest_y(o); if (o->y > 5) o->vy = minf(o->vy, 0);
            if (o->y <= low) {
                float grip = ball ? .4f : 7.f;
                o->y = low; if (o->vy < -2.2f) o->vy *= ball ? -.6f : -.32f; else o->vy = 0;
                sp = sp > .001f ? maxf(0, sp - (grip * g.grav + (ball ? sp * .3f : sp * .8f)) * STEP) / sp : 0; o->vx *= sp; o->vz *= sp;
                if (!ball) {            /* a box comes down on the nearest side */
                    float t = (float)(int)(o->tilt / (PI / 2) + (o->tilt < 0 ? -.5f : .5f)) * (PI / 2), e = t - o->tilt;
                    o->tv += e * 90 * STEP; o->tv *= .86f;
                    if (o->vy == 0 && fabs_(e) < .03f && fabs_(o->tv) < .2f && o->vx * o->vx + o->vz * o->vz < .02f) { o->tilt = t; o->y = low; o->y = rest_y(o); o->tv = o->vx = o->vz = 0; o->state = STILL; g.n_loose--; }
                } else if (o->vy == 0 && o->vx * o->vx + o->vz * o->vz < .01f) { o->tv = o->vx = o->vz = 0; o->state = STILL; g.n_loose--; }
            }
            relink(i);
        } else if (o->state == FALL) {
            hole_t *h = &ho[o->hole]; float grav = (26.f + h->r * 1.6f) * (.45f + .55f * g.grav), dx, dz, d, room, lim = m->h > 6 ? .7f : 9.f;
            o->vy -= grav * STEP; o->y += o->vy * STEP;
            o->tilt += o->tv * STEP; if (o->tilt > lim) { o->tilt = lim; o->tv = 0; } if (o->tilt < -lim) { o->tilt = -lim; o->tv = 0; }
            if (h->alive) {
                float vx = h->vx * .6f, vz = h->vz * .6f, out;
                o->x += (o->vx * .5f + vx) * STEP; o->z += (o->vz * .5f + vz) * STEP;
                dx = o->x - h->x; dz = o->z - h->z; d = root(dx * dx + dz * dz); room = maxf(0, h->r - foot(o->model) * .95f);
                if (d > room && d > .001f) {            /* against the wall: bounces off and turns over */
                    float n = minf(lerpf(d, room, 9 * STEP), h->r);
                    dx /= d; dz /= d; o->x = h->x + dx * n; o->z = h->z + dz * n;
                    out = o->vx * dx + o->vz * dz; if (out > 0) { o->vx -= 1.5f * out * dx; o->vz -= 1.5f * out * dz; o->tv += (o->lx * dx + o->lz * dz > 0 ? -.5f : .5f) * minf(out, 6) / (1 + m->h * .3f); }
                }
            }
            if (o->y < -minf(m->h * .55f, 2.2f + h->r * .3f)) swallow(i);
            if (o->y < -m->h - h->r * 1.6f - 3) { unlink_obj(i); o->state = GONE; }
        }
    }
}
/* A car meets something light in the road, or someone walking kicks a ball. */
static void bump(int i, int by, float fx, float fz, float speed, int walks)
{
    int c = cell_of(ob[by].x + fx * 1.5f, ob[by].z + fz * 1.5f);
    if (walks == 2) {           /* a giant: lamp posts and cars fly aside, and people run */
        float w = minf(MODEL[ob[by].model].hx, 3) + .5f, x = ob[by].x + fx * 2.4f, z = ob[by].z + fz * 2.4f; int cx = clampi((int)(x * .125f), 1, CELLS - 2), cz = clampi((int)(z * .125f), 1, CELLS - 2);
        for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) for (int k = head[(cz + b) * CELLS + cx + a]; k >= 0; k = ob[k].next) {
            obj_t *o = &ob[k]; float dx = o->x - ob[by].x, dz = o->z - ob[by].z, f = dx * fx + dz * fz, s = dx * fz - dz * fx, side = s > 0 ? 1.f : -1.f, need = MODEL[o->model].need;
            if (k == by || f < -1 || f > w + 5 || fabs_(s) > w + 3 || o->model == M_COIN || o->model == M_CHEST) continue;
            if (o->state == MOVE && walker(o->model)) { for (int q = 0; q < n_mo; q++) if (mo[q].o == k && mo[q].scare <= 0) { mo[q].scare = 1.4f; o->lx = fx * .5f + fz * side * .86f; o->lz = fz * .5f - fx * side * .86f; } continue; }
            if (need > 2.6f || f > w + .6f || fabs_(s) > w || walker(o->model) || (o->state != STILL && o->state != MOVE)) continue;
            if (!set_loose(k, fx * speed * 1.2f + fz * side * 3, need > 1.9f ? 2.4f : 4, fz * speed * 1.2f - fx * side * 3)) return;
            o->tv = need > 1.9f ? 1.6f : 3.4f;
        }
        return;
    }
    for (int k = head[c]; k >= 0; k = ob[k].next) {
        obj_t *o = &ob[k]; float dx = o->x - ob[by].x, dz = o->z - ob[by].z, a = dx * fx + dz * fz, b = fabs_(dx * fz) + fabs_(dz * fx), len = walks ? .5f : MODEL[ob[by].model].hz;
        if (k == by || (o->state != STILL && o->state != LOOSE) || MODEL[o->model].need > (walks ? .85f : 1.25f) || a < 0 || a > len + .5f || b > (walks ? .6f : 1.3f) || walker(o->model) || o->model == M_COIN || o->model == M_CHEST || o->model == M_BOMB || o->model == M_BIGBOMB) continue;
        if (walks && !rolls(o->model)) continue;
        if (ob[k].state == LOOSE && ob[k].y > rest_y(&ob[k]) + .15f) continue;          /* already in the air */
        if (!set_loose(k, fx * speed * 1.3f + span(-.6f, .6f), walks ? 1.4f : speed * .42f, fz * speed * 1.3f + span(-.6f, .6f))) return;
        if (!rolls(o->model)) o->tv = span(3, 7) * (rnd() < .5f ? -1 : 1);
    }
    (void)i;
}

/* ---- power-ups ---- */
static void place_power(int k, float wait)
{
    power_t *p = &pu[k]; int v = pick(2); float mid = (float)pick(NB + 1) * BLOCK + 4, s = (float)pick(NB) * BLOCK + span(12, 36);
    *p = (power_t){ v ? mid : s, v ? s : mid, wait, pick(n_ho < 2 ? N_POWERS - 1 : N_POWERS) };
}
static void step_powers(void)
{
    for (int k = 0; k < N_PICKUPS && g.powers; k++) {
        power_t *p = &pu[k]; if (p->wait > 0) { p->wait -= STEP; continue; }
        for (int i = 0; i < n_ho; i++) { hole_t *h = &ho[i]; float dx = h->x - p->x, dz = h->z - p->z, r = h->r + .5f;
            if (!h->alive || dx * dx + dz * dz > r * r) continue;
            h->power = p->kind; h->power_t = p->kind == FREEZE ? 5 : 8; if (!i) g.grabbed++;
            puff(p->x, p->z, 1, 8, 0xffe98a); place_power(k, span(9, 16)); break; }
    }
    for (int i = 0; i < n_ho; i++) if (ho[i].power_t > 0) { ho[i].power_t -= STEP; if (ho[i].power_t <= 0 || !ho[i].alive) { ho[i].power_t = 0; ho[i].power = -1; } }
}
static int frozen(int i) { for (int k = 0; k < n_ho; k++) if (k != i && ho[k].power == FREEZE && ho[k].alive) return 1; return 0; }

/* ---- the hit list: find so many of one thing ---- */
static void next_want(void)
{
    static int16_t have[N_MODELS]; int best = -1, tries = 0; float r = ho[0].r, low = 9;
    for (int k = 0; k < N_MODELS; k++) have[k] = 0;
    for (int i = 0; i < n_ob; i++) if (ob[i].state != GONE && ob[i].state != FALL) have[ob[i].model]++;
    for (int k = pick(N_MODELS); tries < N_MODELS; tries++, k = (k + 7) % N_MODELS) {
        float need = MODEL[k].need, d = fabs_(need - r * .72f) / (r + 1) + rnd() * .5f;
        if (k == g.want || k == M_POWER || k == M_BOMB || k == M_BIGBOMB || have[k] < 3 || need > r * 1.05f || (need < r * .2f && need < 1)) continue;
        if (d < low) { low = d; best = k; }
    }
    if (best < 0) for (int k = 0; k < N_MODELS; k++) if (have[k] && MODEL[k].need <= r && (best < 0 || have[k] > have[best])) best = k;
    if (best < 0) best = M_PERSON;
    g.want = best; g.want_have = 0; g.want_t = 0;
    g.want_n = mini(maxi(1, have[best]), (MODEL[best].pts >= 30 ? 1 : MODEL[best].pts >= 6 ? 2 : MODEL[best].pts >= 3 ? 3 : 4) + mini(4, g.lists / 5));
}
static int nearest(int m)                   /* the nearest thing of a kind; -1: the nearest giant */
{
    int at = -1; float low = 1e9f;
    for (int i = 0; i < n_ob; i++) if ((m < 0 ? giant(ob[i].model) : ob[i].model == m) && ob[i].state != GONE && ob[i].state != FALL) { float dx = ob[i].x - ho[0].x, dz = ob[i].z - ho[0].z, d = dx * dx + dz * dz; if (d < low) { low = d; at = i; } }
    return at;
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
        if (m->walks == 1 && (turn + (uint32_t)i) % 6 == 0) { if (hole_near(o->x, o->z, 5.5f, &ex, &ez)) { m->scare = 1.2f; o->lx = ex; o->lz = ez; } }
        if (m->walks == 2) {                /* a giant hurries off the other way from a hole that could take it */
            float reach = MODEL[o->model].need * .85f; int near_ = 0; m->scare = maxf(0, m->scare - STEP);
            for (int k = 0; k < n_ho; k++) if (ho[k].alive && ho[k].r > reach) { float a = ho[k].x - o->x, b = ho[k].z - o->z, d = root(a * a + b * b) + .01f; if (d - ho[k].r > 20) continue; near_ = 1; if ((a * fx + b * fz) / d > .3f && m->scare <= 0) { m->dir = (m->dir + 2) & 3; m->scare = 4; fx = -fx; fz = -fz; } }
            if (near_) want *= 1.6f;
        }
        if (!m->walks && (turn + (uint32_t)i) % 8 == 0) {       /* brake behind another car; swerve for no one */
            m->wait = 0;
            for (int k = 0; k < n_mo; k++) if (k != i && mo[k].walks != 1 && ob[mo[k].o].state == MOVE) { float a = ob[mo[k].o].x - o->x, b = ob[mo[k].o].z - o->z, f = a * fx + b * fz, s = fabs_(a * fz) + fabs_(b * fx); if (f > 0 && f < (mo[k].walks ? 12 : 9) && s < (mo[k].walks ? 3.4f : 1.6f) && (mo[k].dir == m->dir || k < i || mo[k].walks)) m->wait = 1; }
        }
        if (m->wait > 0) want = 0;
        if ((turn + (uint32_t)i) % (m->walks ? 6 : 3) == 1 && m->speed > .8f) bump(i, m->o, fx, fz, m->speed, m->walks);
        if (m->scare > 0 && m->walks == 1) { m->scare -= STEP; want = 4.6f; fx = o->lx; fz = o->lz; }
        m->speed += clampf(want - m->speed, -14 * STEP, 8 * STEP);
        {
            float ox = o->x, oz = o->z, rx = (o->x - 4) / BLOCK, rz = (o->z - 4) / BLOCK; int c;
            o->x = clampf(o->x + fx * m->speed * STEP, .7f, MAP - .7f); o->z = clampf(o->z + fz * m->speed * STEP, .7f, MAP - .7f);
            if (m->scare <= 0 || m->walks == 2) {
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
        {   /* one step after another; the ground feels a giant's */
            float was = m->gait; int big = m->walks == 2; m->gait += m->speed * STEP * (big ? 4.f / (MODEL[o->model].h + 1.4f) : 2.6f); if (m->gait > 64 * PI) { m->gait -= 64 * PI; was -= 64 * PI; }
            o->swing = m->walks ? (int8_t)(sine(m->gait) * (big ? 74 : m->scare > 0 ? 110 : 80)) : 0; o->y = big ? .14f * fabs_(cosine(m->gait)) : m->walks ? fabs_(cosine(m->gait)) * (g.grav < 1 ? .34f : .07f) : 0;
            if (big && (int)(m->gait / PI + 64) != (int)(was / PI + 64)) { float dx = o->x - ho[0].x, dz = o->z - ho[0].z, d = dx * dx + dz * dz; if (d < 34 * 34) puff(o->x, o->z, 1.3f, 3, 0xd8cfc0); if (d < 18 * 18 && g.playing) g.shake_big = maxi(g.shake_big, 2); }
        }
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
        if ((o->state != STILL && o->state != MOVE && o->state != LEAN && o->state != LOOSE) || MODEL[o->model].need > h->r) continue;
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
            if (!g.over && h->back < 1e5f) { h->back -= STEP; if (h->back <= 0) { spawn(i, 1); g.alive++; } }
            continue;
        }
        if (h->ai) { if (h->power != FREEZE && frozen(i)) { h->dx = h->dz = 0; } else steer(i); }
        want = LEVEL_R[h->level] + (h->level + 1 < LEVELS ? .45f * (LEVEL_R[h->level + 1] - LEVEL_R[h->level]) * (h->score - (float)LEVEL_P[h->level]) / (float)(LEVEL_P[h->level + 1] - LEVEL_P[h->level]) : 0);
        if (h->power == GIANT) want = minf(want * 1.3f + .3f, want + 2.4f);
        if (!i && g.end > 0) want = 34 - g.end * 4;           /* the landmark was the cork: down goes everything round it */
        h->r += (want - h->r) * minf(1, (!i && g.end > 0 ? 1.6f : 5) * STEP); h->grow = maxf(0, h->grow - STEP * 1.6f); h->boost = maxf(0, h->boost - STEP);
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
    step_objects(); step_movers(); step_powers();
    if (g.combo_t > 0) { g.combo_t -= STEP; if (g.combo_t <= 0) g.combo = 0; }
    g.bonus_t = maxf(0, g.bonus_t - STEP); g.want_t += STEP; if (g.calm > 0) g.calm--;
    if (g.end > 0) { g.end = maxf(.001f, g.end - STEP); if ((int)(g.end * 60) % 9 == 0) g.shake_big = 9; }
    if (g.mode == MONSTERS && g.playing && (int)(g.t * 60) % 45 == 0) march_in();
    for (int i = 0; i < 48; i++) if (bits[i].life > 0) { bit_t *b = &bits[i]; b->t += STEP; b->vy -= 16 * STEP; b->x += b->vx * STEP; b->y += b->vy * STEP; b->z += b->vz * STEP; if (b->t > b->life || b->y < 0) b->life = 0; }
    for (int i = 0; i < 8; i++) pop[i].t += STEP;
    g.feed_t = maxf(0, g.feed_t - STEP); g.level_up = maxf(0, g.level_up - STEP); g.hurt = maxf(0, g.hurt - STEP); if (g.shake_big > 0) g.shake_big--;
}

static const char *const NAMES[24] = { "NOM NOM", "PIT BOSS", "HOLEY COW", "SINKY", "MR VOID", "GOBBLE", "BIG DIP", "CRATER", "DROPZ", "MUNCHER", "ABYSS", "POTHOLE", "GULPY", "DONUT", "SLURP", "ZERO", "CHOMP", "BLACKOUT", "MIND GAP", "OOPS", "LUNCH", "VACUUM", "PLOP", "MOLE" };
/* The journey: a place each time, with three things to do there before the clock runs out. More rivals come along the way. */
enum { Q_PEOPLE, Q_CARS, Q_TREES, Q_HOMES, Q_TOWERS, Q_SCORE, Q_HOLES, Q_WINS, Q_SIZE, Q_ROUNDS, Q_COMBO, Q_POWERS, Q_GIANTS, N_QUESTS, Q_THING = 64 };         /* Q_THING + a model: so many of that */
static const uint8_t PLACE[N_CITIES] = { DOWNTOWN, SPOOKY, BEACH, JUNGLE, SNOW, FAIR, NEON, CANYON, SWEETS };           /* in the order they are shown and opened */
typedef struct { uint8_t secs, kind[3], n[3]; } stage_t;
static const stage_t STAGE[N_CITIES] = {
    { 120, { Q_PEOPLE, Q_CARS, Q_SIZE }, { 15, 5, 5 } }, { 120, { Q_THING + M_PUMPKIN, Q_THING + M_GRAVE, Q_GIANTS }, { 25, 20, 1 } }, { 120, { Q_PEOPLE, Q_TREES, Q_GIANTS }, { 25, 15, 1 } },
    { 120, { Q_THING + M_EGG, Q_TREES, Q_GIANTS }, { 15, 30, 2 } }, { 130, { Q_TREES, Q_HOMES, Q_SIZE }, { 25, 5, 7 } }, { 130, { Q_PEOPLE, Q_THING + M_POPCORN, Q_THING + M_CAROUSEL }, { 30, 12, 1 } },
    { 130, { Q_CARS, Q_PEOPLE, Q_GIANTS }, { 12, 25, 2 } }, { 130, { Q_HOMES, Q_TREES, Q_SIZE }, { 5, 14, 8 } }, { 140, { Q_PEOPLE, Q_HOMES, Q_SIZE }, { 35, 6, 8 } } };
static int stage_of(int theme) { int k = 0; while (PLACE[k] != theme) k++; return k; }
static void start_round(int mode, int theme, int skin, const char *name, float level, uint32_t seed, int demo)
{
    int used[NHOLES] = { 0 };
    { int day = g.day, powers = g.powers, rivals = g.rivals; g = (__typeof__(g)){ 0 }; g.day = day; g.powers = powers; g.rivals = rivals; }
    for (int i = 0; i < NHOLES; i++) ho[i] = (hole_t){ 0 };
    g.mode = mode; g.playing = !demo; g.stage = stage_of(theme); g.left = mode == JOURNEY ? (float)STAGE[g.stage].secs : (float)RULE[mode].clock;
    build_city(theme, seed);
    n_ho = demo || mode == BATTLE ? NHOLES : mode == JOURNEY ? 1 + g.stage / 2 : 1; pop_at = bit_at = 0;
    for (int i = 0; i < 8; i++) pop[i] = (pop_t){ .t = 99 };
    for (int i = 0; i < 48; i++) bits[i].life = 0;
    for (int i = 0; i < n_ho; i++) {
        hole_t *h = &ho[i]; int k = pick(24), again;
        do { again = 0; for (int j = 0; j < i; j++) if (used[j] == k) again = 1; if (again) k = (k + 1) % 24; } while (again);
        used[i] = k; h->name = i || demo ? NAMES[k] : name; h->skin = i ? 1 + (skin + i * 2 + pick(2)) % 15 : skin; h->ai = i || demo;
        if (h->skin == skin && i) h->skin = (skin + 1) % 16;
        h->skill = clampf((.12f + level * .035f + span(-.12f, .3f)) * (g.rivals == 0 ? .5f : 1) + (g.rivals == 2 ? .3f : 0), .06f, 1);
        spawn(i, 1); h->r = LEVEL_R[0]; h->rank = i + 1;
    }
    if (!demo) { ho[0].level = RULE[mode].first; g.base = ho[0].score = (float)LEVEL_P[ho[0].level]; ho[0].r = LEVEL_R[ho[0].level]; }
    for (int k = 0; k < (mode == MONSTERS && !demo ? 9 : 3); k++) { static const uint8_t M[3] = { M_BONEMAN, M_PUMPKING, M_BONEMAN }; add_giant(mode == MONSTERS && !demo && k % 3 ? M[k % 3] : LOCALS[theme][k % 3], 20 + (float)(k > 3) * 12, k < 2 ? 60 : k < 5 ? 90 : 400); }
    if (mode == GOLD && !demo) lay_coins(); if (mode == BOMBS && !demo) lay_bombs();
    g.alive = n_ho; g.want = -1;
    for (int k = 0; k < N_PICKUPS; k++) place_power(k, 3 + 4 * (float)k);
    if (mode == HUNT && !demo) next_want();
    if (theme == CANYON) for (int i = 0, k = 0; i < n_ob && k < 14; i++) if (ob[i].model == M_TUMBLE && i % 3 == 0) { set_loose(i, 2, 0, span(-1, 1)); k++; }
}
