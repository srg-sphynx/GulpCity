/* gulp.c: Gulp City. This file is the game's rules around the city: screens, rounds, goals,
 * rewards and the save. It includes the rest, so it is all there is to compile. */
#include "gulp.h"
#include "assets.h"
#include "r.h"
#include "world.h"
#include "scene.h"
#include "ui.h"

enum { S_TITLE, S_COUNT, S_PLAY, S_PAUSE, S_OVER, S_RESULT, S_SKINS, S_GOALS, S_STATS, S_SETUP };
enum { O_DRAG, O_TILT, O_FLIP, O_STICK, O_ZOOM, O_RIVALS, O_POWERS, O_SHAKE, O_NAMES, N_OPTS };        /* settings */
typedef struct { uint8_t kind, level, done, pad; int32_t have, want; } goal_t;
#define SAVE_MAGIC 0x59544347u          /* "GCTY" */
typedef struct {
    uint32_t magic, stamp; uint16_t size, version; uint32_t owned;
    int32_t coins, xp, games, wins, eaten, kills, top_score, goal_n, paid;          /* paid: the last day whose twist brought coins */
    uint16_t best[N_MODES][N_CITIES]; uint8_t stars[N_MODES][N_CITIES], opt[14], skin, mode, theme, twist, tilt, name, seen, spare; goal_t goal[3];
    uint32_t sum;
} save_t;
typedef struct {                        /* what 1.2 wrote: read once, then replaced */
    uint32_t magic, stamp; uint16_t size, version; uint32_t owned;
    int32_t coins, xp, best[6][7], games, wins, eaten, kills, top_score, skin, mode, theme, tilt, name, seen, goal_n;
    uint8_t stars[6][7], opt[14]; goal_t goal[3];
    uint32_t sum;
} save2_t;
typedef struct {                        /* and what 1.0 and 1.1 did */
    uint32_t magic, stamp; uint16_t size, version; uint32_t owned;
    int32_t coins, xp, best[3][4], games, wins, eaten, kills, top_score, skin, mode, theme, tilt, name, seen, goal_n;
    uint8_t stars[4]; goal_t goal[3];
    uint32_t sum;
} save1_t;
static save_t sv, sv_out;
static struct {
    gc_config cfg; int screen, prev, dirty, uploads; uint32_t last_ms, seed; float acc, st, t;   /* st: seconds on this screen */
    float cx, cz, across, menu_t, jx, jy, now[3], rest[3]; int joy, felt, lead, beeped;
    int res_coins, res_xp, res_rank, res_pct, res_stars, res_level, res_best, goal_was[3], reset, res_value, res_open, res_day, res_out, page, tab, record, paused, held, mark, mark_at; float show; uint32_t frame; int ui_tris, ui_screen, ui_lost;
} gm;
static uint16_t tex_px[ATLAS_W * ATLAS_H];

/* ---- the save ---- */
static uint32_t sum_of(const void *p, int n) { const uint8_t *b = p; uint32_t h = 2166136261u; for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }
#define SUM_LEN ((int)(sizeof(save_t) - 4))
static const uint8_t OPT_N[N_OPTS] = { 5, 5, 2, 2, 3, 3, 2, 2, 2 }, OPT_0[N_OPTS] = { 2, 2, 0, 1, 1, 1, 1, 1, 1 };
/* what one, two and three stars take. The journey counts seconds left; for the landmark, fewer seconds are better. */
static const uint16_t STARS[N_MODES][3] = { [JOURNEY] = { 1, 15, 35 }, [ULTIMATE] = { 3600, 200, 140 }, [HOLE] = { 30, 60, 90 }, [MONSTERS] = { 8, 20, 36 }, [GOLD] = { 60, 150, 300 }, [BOMBS] = { 400, 900, 1600 }, [FLOATY] = { 12, 28, 45 }, [RUSH] = { 45, 70, 95 }, [HUNT] = { 3, 7, 12 } };
static int stars_for(int mode, int v) { int n = 0; for (int k = 0; k < 3; k++) n += v > 0 && (mode == ULTIMATE ? v <= STARS[mode][k] : v >= STARS[mode][k]); return n; }
/* Reads a save of any kind into *t; 0 if it is damaged or something else. The older ones had other modes:
 * Classic went into Battle, Solo and Relax into Black Hole, and the better record of the two is kept. */
static int save_read(const void *p, int n, save_t *t)
{
    static const uint8_t INTO[6] = { BATTLE, BATTLE, HOLE, RUSH, HUNT, HOLE };
    static save2_t b; static save1_t a; const uint8_t *s = p; int two = n == (int)sizeof b; uint8_t *d = n == (int)sizeof *t ? (uint8_t *)t : two ? (uint8_t *)&b : (uint8_t *)&a;
    if (!p || (n != (int)sizeof *t && !two && n != (int)sizeof a)) return 0;
    for (int i = 0; i < n; i++) d[i] = s[i];
    if (d == (uint8_t *)t) return t->magic == SAVE_MAGIC && t->version == 3 && t->size == sizeof *t && t->sum == sum_of(t, SUM_LEN);
    if (two ? b.magic != SAVE_MAGIC || b.version != 2 || b.size != sizeof b || b.sum != sum_of(&b, (int)sizeof b - 4) : a.magic != SAVE_MAGIC || a.version != 1 || a.size != sizeof a || a.sum != sum_of(&a, (int)sizeof a - 4)) return 0;
    if (!two) {
        b = (save2_t){ .stamp = a.stamp, .owned = a.owned, .coins = a.coins, .xp = a.xp, .games = a.games, .wins = a.wins, .eaten = a.eaten, .kills = a.kills, .top_score = a.top_score, .skin = a.skin, .mode = a.mode, .theme = a.theme, .tilt = a.tilt, .name = a.name, .seen = a.seen, .goal_n = a.goal_n };
        for (int m = 0; m < 3; m++) for (int k = 0; k < 4; k++) b.best[m][k] = a.best[m][k];
        for (int k = 0; k < 4; k++) b.stars[2][k] = a.stars[k];
        for (int k = 0; k < 3; k++) b.goal[k] = a.goal[k];
        for (int k = 0; k < N_OPTS; k++) b.opt[k] = OPT_0[k];
    }
    *t = (save_t){ .magic = SAVE_MAGIC, .stamp = b.stamp, .owned = b.owned, .coins = b.coins, .xp = b.xp, .games = b.games, .wins = b.wins, .eaten = b.eaten, .kills = b.kills, .top_score = b.top_score, .goal_n = b.goal_n,
        .skin = (uint8_t)clampi(b.skin, 0, 255), .mode = b.mode >= 0 && b.mode < 6 ? INTO[b.mode] : BATTLE, .theme = b.theme >= 0 && b.theme < 6 ? (uint8_t)b.theme : 0, .twist = MONSTERS, .tilt = b.tilt != 0, .name = (uint8_t)(b.name & 7), .seen = b.seen != 0 };
    for (int m = 0; m < 6; m++) for (int k = 0; k < 6; k++) { int v = clampi(b.best[m][k], 0, 65535), i = INTO[m]; if (i == HOLE) v = mini(v, 100); if (v > t->best[i][k]) t->best[i][k] = (uint16_t)v; if (m < 2 && b.stars[m][k] > t->stars[i][k]) t->stars[i][k] = b.stars[m][k]; if (m >= 2) t->stars[i][k] = (uint8_t)stars_for(i, t->best[i][k]); }
    for (int k = 0; k < 14; k++) t->opt[k] = b.opt[k];
    for (int k = 0; k < 3; k++) t->goal[k] = b.goal[k];
    return 1;
}
uint32_t gc_save_stamp(const void *p, int n) { static save_t t; if (!save_read(p, n, &t)) return 0; return t.stamp ? t.stamp : 1; }
const void *gc_save(int *n)
{
    if (!gm.dirty) return 0;
    gm.dirty = 0; sv.stamp++; sv.magic = SAVE_MAGIC; sv.version = 3; sv.size = sizeof sv; sv.sum = sum_of(&sv, SUM_LEN);
    sv_out = sv; *n = sizeof sv_out; return &sv_out;
}

/* ---- levels and goals ---- */
static int xp_for(int l) { return 60 * l + 25 * l * (l - 1); }      /* total to reach level l + 1, l >= 1 */
static int player_level(void) { int l = 1; while (l < 50 && sv.xp >= xp_for(l)) l++; return l; }
static const char *const MAP_NAME[N_CITIES] = { "DOWNTOWN", "SUNNY BAY", "SNOWVILLE", "NEON NIGHT", "DUSTY GULCH", "SUGAR HILLS", "BONEWOOD", "DINO VALLEY", "WHIRLIGIG PARK" };
static const char *const MODE_NAME[N_MODES] = { "JOURNEY", "BATTLE", "ULTIMATE", "BLACK HOLE", "MONSTER NIGHT", "GOLD RUSH", "BOMB SQUAD", "FLOATY", "RUSH", "WISH LIST" };
static const char *const MODE_HINT[N_MODES] = { "THREE GOALS OPEN THE NEXT PLACE", "BE THE BIGGEST WHEN TIME IS UP", "GROW AND SWALLOW THE LANDMARK", "START HUGE AND EAT IT ALL", "EVERY GIANT WINS YOU TIME", "FOLLOW THE COINS", "EAT EVERYTHING BUT THE BOMBS", "THINGS DRIFT YOUR WAY", "EVERY BITE WINS YOU TIME", "FIND WHAT IT ASKS FOR" };
static const uint8_t MODE_ICON[N_MODES] = { A_MAP, A_CROWN, A_CUP, A_HOLE, A_SKULL, A_COIN, A_BOMB, A_BUBBLE, A_CLOCK, A_GOAL };
static const uint32_t MODE_C[N_MODES] = { 0xe07a1e, 0xd9446a, 0xc23c38, 0x5b35c4, 0x5b48c9, 0xc48a10, 0xb83c58, 0x2f86d8, 0x3f9a46, 0xb04ab0 };
static int timed(int m) { return RULE[m].clock > 0; }
static int is_open(int mode, int theme) { int k = stage_of(theme); return mode != JOURNEY || !k || sv.stars[JOURNEY][PLACE[k - 1]] > 0 || sv.stars[JOURNEY][theme] > 0; }
static int todays(void) { return N_MAIN + (gm.cfg.day > 0 ? gm.cfg.day % (N_MODES - N_MAIN) : 0); }          /* the twist of the day */
static int pays(int m) { return gm.cfg.day > 0 && m == todays() && sv.paid != gm.cfg.day; }
static const char *const THING[N_MODELS] = {
    [M_PERSON] = "PEOPLE", [M_CONE] = "CONES", [M_HYDRANT] = "HYDRANTS", [M_BIN] = "BINS", [M_MAIL] = "MAILBOXES", [M_SIGN] = "SIGNS", [M_GIFT] = "PRESENTS", [M_BARREL] = "BARRELS", [M_SNOWMAN] = "SNOWMEN", [M_FLOWERS] = "FLOWERS",
    [M_BUSH] = "BUSHES", [M_CRATE] = "CRATES", [M_LAMP] = "STREET LAMPS", [M_LIGHT] = "TRAFFIC LIGHTS", [M_BENCH] = "BENCHES", [M_TABLE] = "PARASOLS", [M_TREE] = "TREES", [M_PINE] = "PINES", [M_PALM] = "PALMS", [M_HEDGE] = "HEDGES", [M_FENCE] = "FENCES",
    [M_CAR] = "CARS", [M_VAN] = "VANS", [M_BOAT] = "BOATS", [M_KIOSK] = "KIOSKS", [M_STOP] = "BUS STOPS", [M_STATUE] = "STATUES", [M_TRUCK] = "TRUCKS", [M_BUS] = "BUSES", [M_FOUNTAIN] = "FOUNTAINS", [M_IGLOO] = "IGLOOS", [M_TANK] = "WATER TOWERS",
    [M_BILLBOARD] = "BILLBOARDS", [M_LIGHTHOUSE] = "LIGHTHOUSE", [M_CRANE] = "CRANES", [M_CABIN] = "CABINS", [M_XMAS] = "GREAT TREE", [M_HOUSE] = "HOUSES", [M_VILLA] = "VILLAS", [M_CAFE] = "CAFES", [M_SHOP] = "SHOPS", [M_ARCADE] = "ARCADES",
    [M_APART] = "FLATS", [M_BRICK] = "BRICK BLOCKS", [M_OFFICE] = "OFFICES", [M_NEON] = "NEON TOWERS", [M_TOWER] = "TOWERS", [M_SKY] = "SKYSCRAPERS", [M_WHEEL] = "FERRIS WHEEL", [M_STADIUM] = "STADIUM",
    [M_BALL] = "BEACH BALLS", [M_DOG] = "DOGS", [M_SCOOTER] = "SCOOTERS", [M_SLIDE] = "SLIDES", [M_POOL] = "POOLS", [M_BALLOON] = "BALLOONS", [M_CACTUS] = "CACTUSES", [M_BOULDER] = "BOULDERS", [M_TUMBLE] = "TUMBLEWEEDS", [M_HAY] = "HAY BALES",
    [M_WAGON] = "WAGONS", [M_ADOBE] = "MUD HOUSES", [M_SALOON] = "SALOONS", [M_WINDMILL] = "WINDMILL", [M_MESA] = "THE MESA", [M_LOLLY] = "LOLLIPOPS", [M_GUMDROP] = "GUMDROPS", [M_CANE] = "CANDY CANES", [M_CUPCAKE] = "CUPCAKES", [M_GINGER] = "COOKIE HOUSES",
    [M_CAKE] = "CAKES", [M_DONUT] = "DONUT SHOPS", [M_GUMBALL] = "GUM MACHINES", [M_BONES] = "SKELETONS", [M_GHOST] = "GHOSTS", [M_PENGUIN] = "PENGUINS", [M_RAPTOR] = "RAPTORS", [M_DEADTREE] = "BARE TREES", [M_GRAVE] = "GRAVES", [M_PUMPKIN] = "PUMPKINS", [M_CRYPT] = "CRYPTS", [M_HAUNTED] = "HAUNTED HOUSES", [M_FERN] = "FERNS", [M_EGG] = "EGGS", [M_HUT] = "HUTS", [M_TEMPLE] = "TEMPLES", [M_CAMP] = "TENTS",
    [M_CAROUSEL] = "CAROUSELS", [M_HELTER] = "BIG SLIDES", [M_POPCORN] = "POPCORN", [M_COIN] = "COINS", [M_CHEST] = "CHESTS", [M_CLOCK] = "THE GREAT CLOCK", [M_KRAKEN] = "THE KRAKEN", [M_YETI] = "THE YETI", [M_MECHA] = "THE MECHA", [M_CASTLE] = "THE CANDY CASTLE", [M_BONEKING] = "THE BONE KING", [M_VOLCANO] = "THE VOLCANO", [M_BIGTOP] = "THE BIG TOP", [M_POWER] = "POWER" };
static const char *const PLAYER[8] = { "YOU", "ACE", "BOSS", "CAPTAIN", "GULPER", "LEGEND", "NINJA", "TURBO" };
static const char *const GOAL_TEXT[N_QUESTS] = { "EAT %d PEOPLE", "EAT %d VEHICLES", "EAT %d TREES", "EAT %d HOMES", "EAT %d TOWERS", "SCORE %d IN A ROUND", "SWALLOW %d HOLES", "WIN %d ROUNDS", "REACH SIZE %d", "PLAY %d ROUNDS", "MAKE A COMBO OF %d", "GRAB %d POWER-UPS", "EAT %d GIANTS" };
static const char *const GOAL_WORD[N_QUESTS] = { "PEOPLE", "VEHICLES", "TREES", "HOMES", "TOWERS", "SCORE", "HOLES", "WINS", "SIZE", "ROUNDS", "COMBO", "POWER-UPS", "GIANTS" };
static int goal_pay(const goal_t *q) { return 40 + 20 * q->level; }
static void new_goal(int i)
{
    static const uint16_t W[N_QUESTS][4] = { { 25, 60, 120, 200 }, { 12, 30, 60, 100 }, { 25, 60, 120, 200 }, { 6, 15, 30, 50 }, { 3, 8, 16, 30 }, { 500, 1200, 2200, 3200 }, { 2, 5, 10, 16 }, { 1, 2, 4, 6 }, { 6, 8, 10, 12 }, { 2, 4, 6, 10 }, { 12, 20, 30, 45 }, { 3, 6, 10, 15 }, { 1, 3, 6, 12 } };
    uint32_t r = (uint32_t)(++sv.goal_n) * 2654435761u + (uint32_t)gm.cfg.day * 97u; int k = (int)(r >> 16) % N_QUESTS, clash, l = mini(3, player_level() / 4);
    do { clash = 0; for (int j = 0; j < 3; j++) if (j != i && sv.goal[j].want && sv.goal[j].kind == k) clash = 1; if (clash) k = (k + 1) % N_QUESTS; } while (clash);
    sv.goal[i] = (goal_t){ .kind = (uint8_t)k, .level = (uint8_t)l, .want = W[k][l] };
}
static int eaten(int from_kind)
{
    const int *c = g.count;
    if (from_kind >= Q_THING) return c[from_kind - Q_THING];
    switch (from_kind) {
    case Q_PEOPLE: return c[M_PERSON] + c[M_BONES] + c[M_GHOST]; case Q_GIANTS: return g.giants;
    case Q_CARS: return c[M_CAR] + c[M_VAN] + c[M_BUS] + c[M_TRUCK] + c[M_WAGON] + c[M_BOAT];
    case Q_TREES: return c[M_TREE] + c[M_PINE] + c[M_PALM] + c[M_BUSH] + c[M_XMAS] + c[M_CACTUS] + c[M_LOLLY] + c[M_DEADTREE] + c[M_FERN];
    case Q_HOMES: return c[M_HOUSE] + c[M_VILLA] + c[M_CABIN] + c[M_IGLOO] + c[M_ADOBE] + c[M_GINGER] + c[M_HAUNTED] + c[M_HUT];
    case Q_TOWERS: return c[M_APART] + c[M_BRICK] + c[M_OFFICE] + c[M_NEON] + c[M_TOWER] + c[M_SKY] + c[M_CAKE] + c[M_GUMBALL] + c[M_TEMPLE];
    case Q_SCORE: return (int)ho[0].score; case Q_HOLES: return ho[0].kills; case Q_SIZE: return ho[0].level + 1; case Q_COMBO: return g.best_combo; case Q_POWERS: return g.grabbed;
    default: return 0; }
}
static int goal_now(int i)              /* progress including the round being played */
{
    const goal_t *q = &sv.goal[i]; int e = eaten(q->kind);
    return q->kind == Q_SCORE || q->kind == Q_SIZE || q->kind == Q_COMBO ? maxi(q->have, e) : q->have + e;
}

/* the three goals of a place on the journey */
static int stage_have(int i) { const stage_t *s = &STAGE[g.stage]; return mini(s->n[i], eaten(s->kind[i])); }
static int stage_done(void) { int n = 0; for (int i = 0; i < 3; i++) n += stage_have(i) >= STAGE[g.stage].n[i]; return n; }
static const char *word_of(int kind) { return kind >= Q_THING ? THING[kind - Q_THING] : GOAL_WORD[kind]; }
/* in a battle: the holes that are here or will be back */
static int still_in(void) { int n = 0; for (int i = 0; i < n_ho; i++) n += ho[i].alive || ho[i].back < 1e5f; return n; }
static int is_out(void) { return !ho[0].alive && ho[0].back > 1e5f; }

/* ---- moving between screens ---- */
static void go(int s) { gm.prev = gm.screen; gm.screen = s; gm.st = 0; ui.px = ui.py = -999; ui.tap = 0; }
static uint32_t reseed(void) { gm.seed = gm.seed * 1664525u + 1013904223u + gm.last_ms; return gm.seed | 1; }
static void rules(void) { g.powers = sv.opt[O_POWERS]; g.rivals = sv.opt[O_RIVALS]; }
static void demo(void) { rules(); start_round(BATTLE, sv.theme, sv.skin, "", 8, reseed(), 1); gm.lead = 0; gm.cx = ho[0].x; gm.cz = ho[0].z; gm.across = 26; for (int i = 0; i < NHOLES; i++) give(i, 90 + 60 * (float)i); gm.menu_t = 0; }
static void begin(void)
{
    rules(); start_round(sv.mode, sv.theme, sv.skin, PLAYER[sv.name & 7], (float)player_level(), reseed(), 0);
    gm.cx = ho[0].x; gm.cz = ho[0].z; gm.across = 34; gm.acc = 0; gm.joy = 0; gm.mark = -1; gm.mark_at = 0;
    for (int i = 0; i < 3; i++) gm.goal_was[i] = 0;
    if (sv.mode >= N_MAIN) sv.twist = sv.mode;
    go(S_COUNT);
}
static void finish(void)
{
    /* how many points make a coin: the modes that bring the most points pay the least for each */
    static const uint8_t PER[N_MODES] = { 25, 28, 60, 110, 110, 90, 30, 100, 25, 80 };
    int m = sv.mode, rank = m != BATTLE ? 1 : is_out() ? still_in() + 1 : still_in() == 1 ? 1 : ho[0].rank, score = (int)(ho[0].score - g.base), was = player_level(), solo = alone(m), won, old = sv.best[m][sv.theme], next = mini(g.stage + 1, N_CITIES - 1), shut = !is_open(JOURNEY, PLACE[next]);
    g.over = 1; gm.res_out = is_out(); score = maxi(0, score);
    gm.res_rank = rank; gm.res_pct = clampi((int)(100.f * g.gone / maxf(1, g.total) + .5f), 0, 100);
    gm.res_value = m == JOURNEY ? (stage_done() == 3 ? maxi(1, (int)g.left) : 0) : m == ULTIMATE ? (int)g.mark_t : m == RUSH ? (int)g.t : m == HUNT ? g.lists : m == MONSTERS ? g.giants : m == GOLD ? g.coins : m == BATTLE || m == BOMBS ? score : gm.res_pct;
    gm.res_stars = solo ? stars_for(m, gm.res_value) : rank == 1 ? 3 : rank <= 3 ? 2 : rank <= 5;
    won = m == BATTLE ? rank == 1 : m == JOURNEY && gm.res_value > 0;
    gm.res_coins = score / PER[m] + (solo ? gm.res_stars * 15 : rank == 1 ? 60 : rank == 2 ? 35 : rank == 3 ? 20 : 5) + (m == GOLD ? g.coins / 4 : 0);
    gm.res_day = pays(m) && gm.res_stars > 0; if (gm.res_day) { gm.res_coins += 100; sv.paid = gm.cfg.day; }
    gm.res_xp = 15 + score / (PER[m] * 4 / 5) + gm.res_stars * 12;
    gm.res_best = gm.res_value > 0 && (m == ULTIMATE ? !old || gm.res_value < old : gm.res_value > old);
    if (gm.res_best) sv.best[m][sv.theme] = (uint16_t)mini(65535, gm.res_value);
    sv.stars[m][sv.theme] = (uint8_t)maxi(sv.stars[m][sv.theme], gm.res_stars);
    gm.res_open = m == JOURNEY && won && shut;
    for (int i = 0; i < 3; i++) {
        goal_t *q = &sv.goal[i]; int h = goal_now(i);
        if (q->kind == Q_WINS) h = q->have + won; if (q->kind == Q_ROUNDS) h = q->have + 1;
        q->have = mini(h, q->want); q->done = q->have >= q->want;
    }
    sv.coins = mini(999999, sv.coins + gm.res_coins); sv.xp += gm.res_xp; sv.games++; sv.wins += won; sv.eaten += ho[0].eaten; sv.kills += ho[0].kills; if (m != HOLE) sv.top_score = maxi(sv.top_score, score); sv.seen = 1;
    gm.res_level = player_level() > was ? player_level() : 0; if (gm.res_level) sv.coins = mini(999999, sv.coins + 25); gm.show = 0; gm.dirty = 1;
    go(S_OVER);
}
static void fresh(void)
{
    uint32_t stamp = sv.stamp; sv = (save_t){ 0 }; sv.stamp = stamp; sv.owned = 1; sv.coins = 40; sv.twist = (uint8_t)todays(); for (int i = 0; i < N_OPTS; i++) sv.opt[i] = OPT_0[i];
    for (int i = 0; i < 3; i++) new_goal(i);
}
void gc_init(const gc_config *c, const void *save, int size)
{
    gm = (__typeof__(gm)){ 0 }; ui = (__typeof__(ui)){ 0 }; g = (__typeof__(g)){ 0 };
    gm.cfg = *c; gm.seed = c->seed;
    if (save_read(save, size, &sv)) {
        for (int i = 0; i < N_OPTS; i++) if (sv.opt[i] >= OPT_N[i]) sv.opt[i] = OPT_0[i];
        for (int m = 0; m < N_MODES; m++) for (int k = 0; k < N_CITIES; k++) { sv.stars[m][k] = (uint8_t)mini(3, sv.stars[m][k]); }
        /* the sum says it is what was written; this keeps an older or odd one from reaching past the tables */
        sv.owned = (sv.owned & ((1u << N_SKINS) - 1)) | 1; if (sv.skin >= N_SKINS || !(sv.owned >> sv.skin & 1)) sv.skin = 0; if (sv.twist < N_MAIN || sv.twist >= N_MODES) sv.twist = MONSTERS;
        if (sv.mode >= N_MODES) sv.mode = 0; if (sv.theme >= N_CITIES) sv.theme = 0; sv.coins = clampi(sv.coins, 0, 999999); sv.xp = maxi(0, sv.xp);
        for (int i = 0; i < 3; i++) if (sv.goal[i].kind >= N_QUESTS || sv.goal[i].want <= 0 || sv.goal[i].level > 3) new_goal(i);
    } else { sv.stamp = 0; fresh(); }
    if (sv.mode < N_MAIN && pays(todays())) sv.twist = (uint8_t)todays();        /* a new day, a new twist to try */
    if (!is_open(sv.mode, sv.theme)) sv.theme = 0;
    demo(); gm.screen = S_TITLE;
}
void gc_pause(void) { if (gm.screen == S_PLAY || gm.screen == S_COUNT) go(S_PAUSE); }

/* ---- pictures ---- */
const uint16_t *gc_texture(int id, int *w, int *h, int *alpha)
{
    static const uint8_t *const SRC[N_CITIES + 4] = { GROUND0, GROUND1, GROUND2, GROUND3, GROUND4, GROUND5, GROUND6, GROUND7, GROUND8, WORLD0, WORLD1, UI_TEX, ART_TEX };
    int half = (id >= TEX_GROUND_S && id < TEX_WORLD) || (id >= TEX_WORLD_S && id < TEX_UI), n = 0, a = id >= TEX_UI;
    const uint8_t *s = SRC[id < TEX_GROUND_S ? id : id < TEX_WORLD_S ? id - N_CITIES : id - N_CITIES - 2];
    while (n < ATLAS_W * ATLAS_H) {
        int ctl = *s++;
        for (int k = 0; k < 8 && n < ATLAS_W * ATLAS_H; k++, ctl >>= 1) {
            if (ctl & 1) { int d = s[0] | (s[1] & 15) << 8, l = s[1] >> 4; s += 2; if (l == 15) l += *s++; for (l += 2; l > 0 && n < ATLAS_W * ATLAS_H; l--, n++) tex_px[n] = tex_px[n - d]; }
            else { tex_px[n++] = (uint16_t)(s[0] | s[1] << 8); s += 2; }
        }
    }
    *w = ATLAS_W; *h = ATLAS_H; *alpha = a;
    if (half) {
        for (int y = 0; y < ATLAS_H / 2; y++) for (int x = 0; x < ATLAS_W / 2; x++) {
            int r = 0, gg = 0, b = 0; for (int k = 0; k < 4; k++) { int p = tex_px[(y * 2 + (k >> 1)) * ATLAS_W + x * 2 + (k & 1)]; r += p >> 11; gg += p >> 5 & 63; b += p & 31; }
            tex_px[y * ATLAS_W / 2 + x] = (uint16_t)((r + 2) >> 2 << 11 | (gg + 2) >> 2 << 5 | (b + 2) >> 2);
        }
        *w /= 2; *h /= 2;
    }
    return tex_px;
}

/* ---- in the round ---- */
/* Where gravity points, smoothed. Shakes and knocks are left out: they are not about 1 g. */
static void feel(const gc_input *in, float dt)
{
    float v[3] = { in->tilt_x, in->tilt_y, in->tilt_z }, l = root(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), k = gm.felt ? minf(1, dt * 14) : 1;
    if (!in->has_tilt || !(l > .6f && l < 1.5f)) return;
    for (int i = 0; i < 3; i++) {
        gm.now[i] = lerpf(gm.now[i], v[i] / l, k);
        /* level is however it is held on the way in; a head start in the countdown hardly shifts it */
        if (gm.screen != S_PLAY || !gm.felt) gm.rest[i] = gm.screen == S_COUNT && gm.st > .1f && gm.felt ? lerpf(gm.rest[i], gm.now[i], minf(1, dt)) : gm.now[i];
    }
    gm.felt = 1;
}
/* How far it has turned since the round began, however it was held then: sideways, and about
 * the screen's level axis (sines, so 15 degrees is .26). Towards the player is down. */
static void lean(float *x, float *y)
{
    const float *n = gm.now, *r = gm.rest; float l;
    if (!gm.felt) { *x = *y = 0; return; }
    static const float FULL[5] = { .42f, .33f, .26f, .18f, .12f };          /* the sine of the angle for full speed, by the setting */
    float full = FULL[sv.opt[O_TILT]]; *x = (n[0] - r[0]) / full; *y = (n[1] * r[2] - n[2] * r[1]) / full; if (sv.opt[O_FLIP]) *y = -*y;
    l = root(*x * *x + *y * *y);
    if (l < .1f) *x = *y = 0; else { float k = minf(1, (l - .1f) / .9f) / l; *x *= k; *y *= k; }     /* starts gently, no jump at the edge */
}
static void controls(const gc_input *in)
{
    hole_t *h = &ho[0];
    if (gm.screen != S_PLAY || !h->alive) { gm.joy = 0; h->dx = h->dz = 0; return; }
    if (sv.tilt && in->has_tilt) {
        float x, y; lean(&x, &y); h->dx = x; h->dz = y;
    }
    if (ui.down) {
        float x = (float)ui.x / ui.s, y = (float)ui.y / ui.s, dx, dy, l;
        if (!gm.joy) { if (inside(ui.x, ui.y, ui.w - 34, 0, 34, 34)) return; gm.joy = 1; gm.jx = x; gm.jy = y; }
        dx = x - gm.jx; dy = y - gm.jy; l = root(dx * dx + dy * dy);
        if (l > 30) { gm.jx = x - dx / l * 30; gm.jy = y - dy / l * 30; dx *= 30 / l; dy *= 30 / l; l = 30; }     /* the stick follows the finger */
        if (l < 3) h->dx = h->dz = 0; else { static const float FULL[5] = { 29, 25, 20, 14, 8 }; float k = minf(1, l / FULL[sv.opt[O_DRAG]]) / l; h->dx = dx * k; h->dz = dy * k; }
    } else { gm.joy = 0; if (!(sv.tilt && in->has_tilt)) h->dx = h->dz = 0; }
}
static void view(float dt)
{
    int f = 0; float want, k = minf(1, dt * 4.5f), look, pitch = 1.04f, sh = 0;
    if (gm.screen == S_TITLE || !g.playing) { int b = 0; for (int i = 1; i < n_ho; i++) if (ho[i].alive && (!ho[b].alive || ho[i].score > ho[b].score)) b = i; if (!ho[gm.lead].alive || ho[b].score > ho[gm.lead].score * 1.3f) gm.lead = b; f = gm.lead; k *= .35f; }
    else if (!ho[0].alive && ho[0].by) f = ho[0].by;
    want = (13.5f + minf(ho[f].r, 14.6f) * 5.3f) * (sv.opt[O_ZOOM] == 0 ? .84f : sv.opt[O_ZOOM] == 2 ? 1.2f : 1); if (gm.screen == S_COUNT) want += 5 * maxf(0, 1.6f - gm.st);
    gm.across = lerpf(gm.across, want, minf(1, dt * 2.2f));
    look = .16f; gm.cx = lerpf(gm.cx, ho[f].x + ho[f].vx * look, k); gm.cz = lerpf(gm.cz, ho[f].z + ho[f].vz * look, k);
    if (g.shake_big > 0 && g.playing && sv.opt[O_SHAKE]) sh = (float)g.shake_big * .0022f * gm.across;
    camera(gm.cx + sh * sine(gm.t * 71), gm.cz + sh * sine(gm.t * 57), gm.across, pitch, gm.screen == S_TITLE ? .02f : -.03f);
}
static void names(void)
{
    int top = 0; for (int i = 0; i < n_ho; i++) if (ho[i].rank == 1) top = i;
    for (int i = 0; i < n_ho; i++) {
        const hole_t *h = &ho[i]; float x, y;
        if (!h->alive || !to_screen(h->x, 0, h->z - h->r * 1.22f, &x, &y)) continue;
        x /= ui.s; y = y / ui.s - 7; if (!sv.opt[O_NAMES]) continue;
        if (x < 4 || x > ui.w - 4 || y < 34 || y > ui.h - 20) continue;
        if (h->r * 1.08f < ho[0].r || !i) text(x, y, 0, 1, i ? 0xc9f7c0 : WHITE, 1, MID, h->name); else text(x, y, 0, 1, h->r > ho[0].r * 1.08f ? 0xffa9a0 : WHITE, 1, MID, h->name);
        if (i == top && n_ho > 1 && h->score > 0) pic(A_CROWN, x, y - 13, 18, 18, WHITE, 1);
    }
    if (n_ho > 1 && top && ho[top].alive && ho[top].score > 0) {        /* where the leader is, when out of sight */
        float x = 0, y = 0, cx = ui.w / 2, cy = ui.h / 2, dx, dy, k;
        to_screen(ho[top].x, 0, ho[top].z, &x, &y); x /= ui.s; y /= ui.s;
        if (x < 0 || x > ui.w || y < 0 || y > ui.h) { dx = x - cx; dy = y - cy; k = minf((cx - 14) / maxf(1, fabs_(dx)), (cy - 62) / maxf(1, fabs_(dy))); if (k < 1) pic(A_CROWN, cx + dx * k, cy + dy * k, 17, 17, WHITE, .85f); }
    }
}
/* A mark over something, or at the edge of the screen on the side where it is. */
static void point_at(int i, int ic, int here)
{
    float x = 0, y = 0, cx = ui.w / 2, cy = ui.h / 2, dx, dy, k;
    if (i < 0 || ob[i].state == GONE || ob[i].state == FALL || !to_screen(ob[i].x, MODEL[ob[i].model].h, ob[i].z, &x, &y)) return;
    x /= ui.s; y = y / ui.s - 12 + 3 * sine(gm.t * 6); dx = x - cx; dy = y - cy; k = minf(1, minf((cx - 14) / maxf(1, fabs_(dx)), (cy - 78) / maxf(1, fabs_(dy)))); if (k < 1 || here) pic(ic, cx + dx * k, cy + dy * k, 19, 19, WHITE, .95f);
}
static void seek(void)                              /* what there is to look for, by mode */
{
    int what = -2, ic = A_GOAL;
    if (g.mode == ULTIMATE) { point_at(g.mark, A_CUP, 1); return; }
    if (g.mode == HUNT && g.want >= 0) what = g.want; if (g.mode == MONSTERS) { what = -1; ic = A_SKULL; } if (g.mode == GOLD) { what = M_COIN; ic = A_COIN; }
    if (g.mode == JOURNEY) for (int i = 2; i >= 0; i--) { int q = STAGE[g.stage].kind[i]; if (stage_have(i) < STAGE[g.stage].n[i] && (q >= Q_THING || q == Q_GIANTS)) { what = q == Q_GIANTS ? -1 : q - Q_THING; ic = q == Q_GIANTS ? A_SKULL : A_GOAL; } }
    if (what == -2) return;
    if (gm.mark_at-- <= 0) { gm.mark = nearest(what); gm.mark_at = 8; }
    point_at(gm.mark, ic, g.mode == HUNT);
}
static void tally(int ic, const char *t) { float w = 32 + text_w(t, 1, .8f); slab(4, 5, w, 25, 12, INK, INK, .72f); pic(ic, 17, 17.5f, 17, 17, WHITE, 1); text(29, 17, 1, .8f, WHITE, 1, LEFT, t); }
static const char *eat_text(const char *t, int n)        /* EAT 3 GIANTS, but EAT 1 GIANT */
{
    char *o = &ui.text[ui.nt]; const char *a; int k = 0; if (ui.nt > (int)sizeof ui.text - 130) return "";
    ui.nt += 40; a = str("EAT %d ", n); while (*a) o[k++] = *a++; while (*t && k < 38) o[k++] = *t++; if (n == 1 && o[k - 1] == 'S') k--; o[k] = 0; return o;
}
static void hud(void)
{
    const hole_t *h = &ho[0]; int lv = h->level, secs = (int)(g.left + .999f); float f = lv + 1 < LEVELS ? (h->score - (float)LEVEL_P[lv]) / (float)(LEVEL_P[lv + 1] - LEVEL_P[lv]) : 1, y;
    names(); seek();
    for (int i = 0; i < 8; i++) if (pop[i].t < .9f && pop[i].pts) {
        float x, py, q = pop[i].t / .9f, k = (pop[i].big ? 1.25f : .8f) * (pop[i].big ? ease_back(minf(1, pop[i].t * 6)) : .75f + .25f * ease_back(minf(1, pop[i].t * 8)));
        if (to_screen(pop[i].x, 0, pop[i].z, &x, &py)) text(x / ui.s, py / ui.s + 8 - 20 * ease_out(q), 1, k, pop[i].big == 3 ? 0xff7a6e : pop[i].big == 2 ? 0xff8fd0 : pop[i].big ? 0xffd23c : WHITE, minf(1, (1 - q) * 3), MID, str(pop[i].big == 3 ? "%d" : "+%d", pop[i].pts));
    }
    /* time */
    { int hot = secs <= 10 && g.left > 0 && timed(g.mode); float k = hot ? 1.1f + .12f * (1 - (g.left - (float)(int)g.left)) : 1; slab(ui.w / 2 - 33, 5, 66, 25, 12, INK, INK, .72f); pic(A_CLOCK, ui.w / 2 - 21, 17.5f, 17, 17, WHITE, 1); text(ui.w / 2 + 9, 17, 1, k * .86f, hot ? 0xff7a6e : WHITE, 1, MID, clock_text(g.left)); }
    if (g.bonus_t > 0 && fabs_(g.bonus) >= 1) text(ui.w / 2 + 38, 17, 0, 1.1f, g.bonus < 0 ? 0xff7a6e : 0x8bf27a, minf(1, g.bonus_t * 2), LEFT, str(g.bonus < 0 ? "%d" : "+%d", (int)(g.bonus + (g.bonus < 0 ? -.5f : .5f))));
    {   /* what it asks for, and what is switched on */
        float top = 35;
        if (g.mode == HUNT && g.want >= 0) {
            float w = 118, in = ease_back(minf(1, g.want_t * 3));
            slab(ui.w / 2 - w / 2, top, w, 27, 11, 0x7b6cf0, 0x4b3cb0, .95f); text_fit(ui.w / 2, top + 8.5f, 0, 1.05f * in, w - 14, WHITE, MID, THING[g.want]); bar(ui.w / 2 - 50, top + 16.5f, 76, 7, (float)g.want_have / (float)maxi(1, g.want_n), 0xffc41e); text(ui.w / 2 + 52, top + 19.5f, 0, .9f, 0xffe98a, 1, RIGHT, str(str("%d/%%d", g.want_have), g.want_n));
            top += 32;
        }
        if (g.mode == ULTIMATE && h->alive) {       /* how large it takes */
            int l = 0; const char *t; while (l + 1 < LEVELS && LEVEL_R[l] < MODEL[MARK[g.theme]].need) l++;
            t = g.end > 0 ? "DOWN IT GOES!" : h->r >= MODEL[MARK[g.theme]].need ? "SWALLOW IT NOW!" : str("AT SIZE %d, SWALLOW", l + 1);
            slab(ui.w / 2 - 63, top, 126, 27, 11, 0xd8504a, 0xa8302e, .95f); text_fit(ui.w / 2, top + 8.5f, 0, .95f, 114, 0xffd9c9, MID, t); text_fit(ui.w / 2, top + 19, 0, 1.05f, 114, WHITE, MID, THING[MARK[g.theme]]); top += 32;
        }
        if (g.mode == BATTLE && g.left <= FINALE && g.left > FINALE - 3) { text(ui.w / 2, top + 9, 0, 1.15f, 0xffc27a, minf(1, g.left - FINALE + 3), MID, "NOBODY COMES BACK NOW!"); top += 20; }
        if (h->power >= 0 && h->alive) { float w = 92; uint32_t c = POWER_C[h->power]; slab(ui.w / 2 - w / 2, top, w, 20, 10, INK, INK, .75f); pic(A_BOLT, ui.w / 2 - w / 2 + 11, top + 10, 18, 18, c, 1); text(ui.w / 2 - w / 2 + 21, top + 7, 0, .85f, WHITE, 1, LEFT, POWER_NAME[h->power]); bar(ui.w / 2 - w / 2 + 21, top + 11.5f, w - 30, 6, h->power_t / (h->power == FREEZE ? 5.f : 8.f), c); }
        else if (h->alive && n_ho > 1 && frozen(0)) text(ui.w / 2, top + 9, 0, 1.1f, 0x9fe8ff, 1, MID, "FROZEN!");
    }
    if (g.combo >= 5 && h->alive) text(14, ui.h - 38, 0, 1.05f + .25f * maxf(0, g.combo_t - .9f) * 5, g.combo >= 20 ? 0xff8fd0 : 0xffe14d, minf(1, g.combo_t * 3), LEFT, str("COMBO X%d", g.combo));
    /* standings */
    y = 8;
    if (g.mode == JOURNEY) {
        slab(4, 5, 82, 46, 8, INK, INK, .62f);
        for (int i = 0; i < 3; i++, y += 13.4f) { int a = stage_have(i), n = STAGE[g.stage].n[i], ok = a >= n; uint32_t c = ok ? 0x8bf27a : WHITE; text_fit(9, y + 5, 0, .84f, 43, c, LEFT, word_of(STAGE[g.stage].kind[i])); if (ok) pic(A_CHECK, 75, y + 5, 12, 12, WHITE, 1); else text(82, y + 5, 0, .84f, 0xffe14d, 1, RIGHT, str(str("%d/%%d", a), n)); }
    } else if (n_ho > 1) {
        int shown = 0;
        slab(4, 5, 76, 45, 8, INK, INK, .55f);
        for (int r = 1; r <= n_ho && shown < 3; r++) for (int i = 0; i < n_ho; i++) if (ho[i].rank == r && (r <= 2 || (ho[0].rank <= 3 ? r == 3 : !i))) {
            uint32_t c = i ? WHITE : 0xffe14d; text(9, y + 5, 0, .84f, c, 1, LEFT, str("%d", r)); text_fit(17, y + 5, 0, .84f, 38, c, LEFT, ho[i].name); text(76, y + 5, 0, .84f, c, 1, RIGHT, str("%d", (int)ho[i].score)); y += 13.4f; shown++;
        }
        if (g.left <= FINALE) { pic(A_HOLE, 15, 61, 17, 17, WHITE, 1); text(26, 61, 0, 1, WHITE, 1, LEFT, str("%d LEFT", still_in())); }
    } else if (g.mode == HUNT) tally(A_CHECK, str("%d", g.lists));
    else if (g.mode == RUSH) tally(A_STAR, clock_text((float)(int)g.t));
    else if (g.mode == MONSTERS) tally(A_SKULL, str("%d", g.giants));
    else if (g.mode == GOLD) tally(A_COIN, str("%d", g.coins));
    else if (g.mode == BOMBS) tally(A_STAR, str("%d", (int)h->score));
    else tally(A_MAP, str("%d%", (int)(100.f * g.gone / maxf(1, g.total))));
    if (button(ui.w - 31, 6, 25, 23, 0x5b64a8, A_PAUSE, 0, 0)) go(S_PAUSE);
    /* size */
    slab(8, ui.h - 25, ui.w - 16, 19, 9.5f, INK, INK, .72f);
    text(17, ui.h - 15.5f, 0, 1, WHITE, 1, LEFT, str("SIZE %d", lv + 1)); bar(61, ui.h - 21, ui.w - 118, 11, f, 0xff4fa3); text(ui.w - 15, ui.h - 15.5f, 0, 1, 0xffe14d, 1, RIGHT, str("%d", (int)h->score));
    if (g.level_up > 0) { float q = 1.6f - g.level_up; text(ui.w / 2, ui.h * .3f - 8 * ease_out(q), 1, 1.15f * ease_back(minf(1, q * 4)), 0xffe14d, minf(1, g.level_up * 3), MID, "BIGGER!"); }
    else if (g.feed_t > 0) { const hole_t *a = &ho[g.feed_a], *b = &ho[g.feed_b]; float q = minf(1, g.feed_t * 2); text(ui.w / 2, 84, 0, 1, g.feed_a == 0 ? 0xffe14d : WHITE, q, MID, a->name); text(ui.w / 2, 97, 0, .9f, g.feed_b == 0 ? 0xff8f80 : 0xd5dcff, q, MID, "SWALLOWED"); text(ui.w / 2, 110, 0, 1, g.feed_b == 0 ? 0xff8f80 : WHITE, q, MID, b->name); }
    for (int i = 0; i < 3; i++) if (gm.screen == S_PLAY && !sv.goal[i].done && sv.goal[i].kind != Q_WINS && sv.goal[i].kind != Q_ROUNDS && !gm.goal_was[i] && goal_now(i) >= sv.goal[i].want) { gm.goal_was[i] = 1; gm.show = 2.4f; }
    if (gm.show > 0 && gm.screen == S_PLAY) { float q = minf(1, minf(gm.show * 3, (2.4f - gm.show) * 5)); slab(ui.w / 2 - 62, ui.h - 56 + 20 * (1 - q), 124, 23, 11, 0x37b26a, 0x24935a, q); pic(A_GOAL, ui.w / 2 - 45, ui.h - 44.5f + 20 * (1 - q), 18, 18, WHITE, q); text(ui.w / 2 + 9, ui.h - 45 + 20 * (1 - q), 0, 1.1f, WHITE, q, MID, "GOAL REACHED!"); }
    if (gm.joy && sv.opt[O_STICK]) { pic(A_RING, gm.jx, gm.jy, 74, 74, WHITE, .28f); pic(A_DISC, gm.jx + h->dx * 24, gm.jy + h->dz * 24, 30, 30, WHITE, .4f); }
    if (!h->alive && !is_out() && gm.screen == S_PLAY) { fill(0, 0, ui.w, ui.h, 0x3a0f3f, 0x3a0f3f, .35f); layer(); text(ui.w / 2, ui.h * .42f, 1, 1.1f, 0xff8f80, 1, MID, "SWALLOWED!"); text(ui.w / 2, ui.h * .42f + 24, 0, 1.1f, WHITE, 1, MID, str("BACK IN %d", (int)(h->back + .99f))); }
    if (!sv.seen && gm.screen == S_PLAY && g.t < 9 && h->eaten < 3) {
        float a = gm.t * 2.4f, x = ui.w / 2 + cosine(a) * 26, py = ui.h * .74f + sine(a) * 12;
        pic(A_HAND, x + 3, py + 8, 34, 34, WHITE, 1); text(ui.w / 2, ui.h * .74f - 34, 0, 1.15f, WHITE, 1, MID, sv.tilt && gm.felt ? "TILT TO MOVE" : "DRAG ANYWHERE TO MOVE"); text(ui.w / 2, ui.h * .74f - 20, 0, 1, 0xd5dcff, 1, MID, "EAT SMALL THINGS FIRST");
    }
}

/* ---- menus ---- */
static void backdrop(void)                          /* behind the menus that hide the city */
{
    fill(0, 0, ui.w, ui.h, 0x5b48c9, 0x2a1b78, 1);
    for (int k = 0; k < 9; k++) { float r = 22 + (float)(k * 13 % 30), y = ui.h + 60 - (float)((int)(gm.t * (6 + (float)(k % 4) * 2) * 10 + (float)k * 911) % (int)((ui.h + 120) * 10)) * .1f, x = (float)(k * 67 % 240) / 240 * ui.w; pic(A_DISC, x, y, r * 2, r * 1.3f, 0xffffff, .05f); }
}
static void purse(float y) { float w = 34 + text_w(str("%d", sv.coins), 1, .8f); slab(ui.w - w - 6, y - 12, w, 24, 12, INK, INK, .7f); pic(A_COIN, ui.w - w + 6, y, 20, 20, WHITE, 1); text(ui.w - 13, y - .5f, 1, .8f, 0xffe98a, 1, RIGHT, str("%d", sv.coins)); }
static int header(const char *t) { int b = button(8, 9, 32, 28, 0xff5d7a, A_HOME, 0, 0); text(48, 22.5f, 1, .95f, WHITE, 1, LEFT, t); return b; }
static void badge(void)
{
    int l = player_level(), a = l > 1 ? xp_for(l - 1) : 0; float f = (float)(sv.xp - a) / (float)(xp_for(l) - a);
    slab(6, 7, 88, 24, 12, INK, INK, .7f); pic(A_STAR, 18, 18.5f, 24, 24, WHITE, 1); text(32, 14.2f, 0, .9f, WHITE, 1, LEFT, str("LEVEL %d", l)); bar(32, 20.5f, 56, 7, f, 0x57d08a);
}
static void arrows(float y, float h, int *d) { *d = 0; if (button(12, y, 26, h, 0x6d5be0, -1, 1, "<")) *d = -1; if (button(ui.w - 38, y, 26, h, 0x6d5be0, -1, 1, ">")) *d = 1; }
/* a record the way its mode counts: points, part of the city, time, or so many of something */
static const char *best_text(const char *lead, int mode, int v)
{
    char *o = &ui.text[ui.nt]; const char *t; int n = 0;
    if (ui.nt > (int)sizeof ui.text - 130) return "";
    t = 0; ui.nt += 40; t = mode == RUSH || mode == ULTIMATE ? clock_text((float)v) : str(mode == HOLE || mode == FLOATY ? "%d%" : mode == JOURNEY ? "%d S LEFT" : "%d", v);
    while (*lead && n < 20) o[n++] = *lead++; while (*t && n < 38) o[n++] = *t++; o[n] = 0; return o;
}
static void title(void)
{
    float bob = sine(gm.t * 1.7f) * 2, in = ease_back(minf(1, gm.st * 1.8f)), y = ui.h - 226; int d, ready = 0, locked = !is_open(sv.mode, sv.theme), k = stage_of(sv.theme), slot = mini(sv.mode, N_MAIN), twist = slot == N_MAIN, pay;
    for (int i = 0; i < 3; i++) ready += sv.goal[i].done;
    fill(0, 0, ui.w, 170, 0x2a1b78, 0x2a1b78, .0f); fill(0, y - 40, ui.w, 80, 0x2a1b78, 0x2a1b78, 0);
    badge(); purse(19);
    pic(A_LOGO, ui.w / 2, 94 + bob, 212 * in, 94 * in, WHITE, 1);
    /* mode */
    arrows(y, 38, &d); if (d) { slot = (slot + d + N_MAIN + 1) % (N_MAIN + 1); sv.mode = slot == N_MAIN ? sv.twist : (uint8_t)slot; gm.dirty = 1; }
    else if (twist && hit(44, y, ui.w - 88, 38)) { sv.mode = sv.twist = (uint8_t)(sv.mode + 1 == N_MODES ? N_MAIN : sv.mode + 1); gm.dirty = 1; }      /* the last slot holds all the twists: a tap shows the next */
    twist = sv.mode >= N_MAIN; pay = pays(sv.mode) && ((int)(gm.t * .5f) & 1); locked = !is_open(sv.mode, sv.theme);
    panel(44, y, ui.w - 88, 38, MODE_C[sv.mode]); pic(MODE_ICON[sv.mode], 62, y + 14, 22, 22, WHITE, 1); text_fit(77, y + 13.5f, 1, .95f, twist ? ui.w - 146 : ui.w - 126, WHITE, LEFT, MODE_NAME[sv.mode]); text_fit(ui.w / 2, y + 29, 0, .85f, ui.w - 98, pay ? 0xffe98a : 0xf0ecff, MID, pay ? "TODAY'S TWIST: +100 COINS" : MODE_HINT[sv.mode]);
    if (twist) pic(A_AGAIN, ui.w - 58, y + 13.5f, 18, 18, WHITE, .95f);
    /* place */
    y += 48; arrows(y, 38, &d); if (d) { k = (k + d + N_CITIES) % N_CITIES; sv.theme = PLACE[k]; gm.dirty = 1; demo(); locked = !is_open(sv.mode, sv.theme); }
    panel(44, y, ui.w - 88, 38, locked ? 0x4a4670 : 0x2d86c9); pic(locked ? A_LOCK : A_MAP, 60, y + 14, 21, 21, WHITE, 1); text_fit(74, y + 13.5f, 1, .95f, ui.w - 124, WHITE, LEFT, MAP_NAME[sv.theme]);
    { int b = sv.best[sv.mode][sv.theme]; text(locked ? ui.w / 2 : 52, y + 29, 0, .85f, 0xe3f3ff, 1, locked ? MID : LEFT, locked ? "CLEAR THE PLACE BEFORE IT" : b ? best_text("BEST ", sv.mode, b) : sv.mode == JOURNEY ? str("PLACE %d OF 9", k + 1) : "NEW HERE"); }
    if (!locked) for (int q = 0; q < 3; q++) pic(q < sv.stars[sv.mode][sv.theme] ? A_STAR : A_STARO, ui.w - 76 + (float)q * 10, y + 29, 12, 12, WHITE, 1);
    /* play */
    y += 50; { float p = locked ? 0 : 1.5f * sine(gm.t * 4); if (button(40 - p, y - p * .5f, ui.w - 80 + 2 * p, 46 + p, locked ? 0x77739c : 0x3fc463, locked ? A_LOCK : A_PLAY, 1, locked ? "LOCKED" : "PLAY") && !locked) { begin(); return; } }
    y += 62;
    { float w = (ui.w - 24 - 24) / 4, x = 12; static const uint32_t C[4] = { 0xff4fa3, 0xff8a2b, 0x2fa8ff, 0x7b6cf0 }; static const uint8_t I[4] = { A_HOLE, A_GOAL, A_CUP, A_GEAR };
      for (int k = 0; k < 4; k++, x += w + 8) { if (button(x, y, w, 40, C[k], I[k], 0, 0)) { go(S_SKINS + k); gm.reset = gm.page = gm.tab = gm.paused = 0; gm.record = sv.mode; return; } if (k == 1 && ready) { pic(A_DISC, x + w - 3, y + 2, 17, 17, INK, 1); pic(A_DISC, x + w - 3, y + 2, 13, 13, 0xff3b4e, 1); text(x + w - 3, y + 1.6f, 0, .9f, WHITE, 1, MID, str("%d", ready)); } } }
}
#define PER_PAGE 16
static void skins(void)
{
    float w = (ui.w - 16 - 18) / 4, h = minf(76, (ui.h - 60 - 58) / 4), y0 = 48; int from = gm.page * PER_PAGE, n = mini(PER_PAGE, N_SKINS - from);
    backdrop(); if (header("HOLES")) { go(S_TITLE); return; } purse(23);
    for (int q = 0; q < n; q++) {
        float x = 8 + (float)(q & 3) * (w + 6), y = y0 + (float)(q >> 2) * (h + 6); int k = from + q, own = sv.owned >> k & 1, on = sv.skin == k, can = sv.coins >= SKIN[k].price;
        slab(x, y, w, h, 9, on ? 0xffe14d : 0x7a68e0, on ? 0xffb62e : 0x4b3cb0, 1);
        pic(A_DISC, x + w / 2, y + h * .4f, 34, 28, PIT, 1);
        if (on) pic(A_CHECK, x + w - 9, y + 9, 17, 17, WHITE, 1); else if (!own) { pic(A_COIN, x + 12, y + h - 9, 13, 13, WHITE, 1); text(x + w / 2 + 6, y + h - 9, 0, .85f, can ? 0xffe98a : 0xb9b2e8, 1, MID, str("%d", SKIN[k].price)); }
        text_fit(x + w / 2, y + h - (own ? 11 : 20), 0, .85f, w - 6, WHITE, MID, SKIN[k].name);
        if (hit(x, y, w, h)) { if (own) { sv.skin = k; gm.dirty = 1; } else if (can) { sv.coins -= SKIN[k].price; sv.owned |= 1u << k; sv.skin = k; gm.dirty = 1; gm.show = 1; } else gm.show = -1; }
    }
    if (button(ui.w / 2 - 44, ui.h - 55, 88, 24, 0x6d5be0, -1, 0, gm.page ? "< BACK" : "MORE >")) gm.page = !gm.page;
    r_state(TEX_WORLD, 1, 0);
    for (int q = 0; q < n; q++) skin_pic(from + q, 8 + (float)(q & 3) * (w + 6) + w / 2, y0 + (float)(q >> 2) * (h + 6) + h * .4f, 15 * (sv.skin == from + q ? 1 + .06f * sine(gm.t * 5) : 1), gm.t, 12);
    r_state(TEX_ART, 1, 0);
    if (gm.show < 0) text(ui.w / 2, ui.h - 12, 0, 1.1f, 0xffb0a0, minf(1, -gm.show * 3), MID, "NOT ENOUGH COINS YET"); else if (gm.show > 0) text(ui.w / 2, ui.h - 12, 0, 1.1f, 0xffe98a, minf(1, gm.show * 3), MID, "NEW HOLE!"); else text(ui.w / 2, ui.h - 12, 0, .9f, 0xc3bcf5, 1, MID, "TAP TO WEAR OR BUY");
}
static void goals(void)
{
    static const uint8_t IC[N_QUESTS] = { A_HAND, A_GOAL, A_GOAL, A_HOME, A_MAP, A_STAR, A_HOLE, A_CUP, A_HOLE, A_PLAY, A_STAR, A_BOLT, A_SKULL };
    backdrop(); if (header("GOALS")) { go(S_TITLE); return; } purse(23);
    for (int i = 0; i < 3; i++) {
        goal_t *q = &sv.goal[i]; float y = 56 + (float)i * 104;
        panel(12, y, ui.w - 24, 90, q->done ? 0x2f9a5c : 0x4b3cb0); pic(IC[q->kind], 32, y + 21, 26, 26, WHITE, 1); text_fit(50, y + 21, 0, 1.2f, ui.w - 70, WHITE, LEFT, str(GOAL_TEXT[q->kind], q->want));
        bar(24, y + 38, ui.w - 48, 12, (float)q->have / (float)q->want, 0x57d08a);
        if (q->done) { if (button(ui.w / 2 - 56, y + 58, 112, 23, 0xffa51e, A_COIN, 1, str("+%d", goal_pay(q)))) { sv.coins = mini(999999, sv.coins + goal_pay(q)); sv.xp += 20 + 10 * q->level; new_goal(i); gm.dirty = 1; } }
        else { text(24, y + 68, 0, 1.1f, 0xcfd2ff, 1, LEFT, str(str("%d / %%d", q->have), q->want)); pic(A_COIN, ui.w - 34 - text_w(str("%d", goal_pay(q)), 0, 1.1f), y + 68, 16, 16, WHITE, 1); text(ui.w - 24, y + 68, 0, 1.1f, 0xffe98a, 1, RIGHT, str("%d", goal_pay(q))); }
    }
    text(ui.w / 2, 382, 0, .95f, 0xc3bcf5, 1, MID, "FINISH A GOAL TO GET A NEW ONE");
}
static void row(float y, const char *t, const char *v) { slab(12, y, ui.w - 24, 20, 9, 0x5a4ac4, 0x4b3cb0, 1); text(22, y + 10, 0, 1.05f, 0xdcdcff, 1, LEFT, t); text(ui.w - 22, y + 10, 0, 1.1f, 0xffe98a, 1, RIGHT, v); }
static void stats(void)
{
    float y = 50; int n = 0; backdrop(); if (header("RECORDS")) { go(S_TITLE); return; }
    for (int k = 0; k < N_SKINS; k++) n += sv.owned >> k & 1;
    row(y, "ROUNDS PLAYED", str("%d", sv.games)); row(y += 22.5f, "WINS", str("%d", sv.wins)); row(y += 22.5f, "BEST SCORE", str("%d", sv.top_score)); row(y += 22.5f, "THINGS EATEN", str("%d", sv.eaten)); row(y += 22.5f, "HOLES SWALLOWED", str("%d", sv.kills)); row(y += 22.5f, "HOLES OWNED", str(str("%d / %%d", n), N_SKINS));
    { int d; y += 27; arrows(y, 32, &d); gm.record = (gm.record + d + N_MODES) % N_MODES; panel(44, y, ui.w - 88, 32, MODE_C[gm.record]); pic(MODE_ICON[gm.record], 60, y + 16, 20, 20, WHITE, 1); text_fit(ui.w / 2 + 8, y + 15.5f, 1, .9f, ui.w - 128, WHITE, MID, MODE_NAME[gm.record]); y += 38; }
    for (int k = 0; k < N_CITIES; k++, y += 20.5f) {
        int at = PLACE[k], b = sv.best[gm.record][at], open = is_open(gm.record, at); slab(12, y, ui.w - 24, 18, 8, open ? 0x2d86c9 : 0x4a4670, open ? 0x2470b0 : 0x3d3960, 1); text(20, y + 9, 0, .92f, open ? WHITE : 0xb9b2e8, 1, LEFT, MAP_NAME[at]);
        for (int q = 0; q < sv.stars[gm.record][at]; q++) pic(A_STAR, 124 + (float)q * 13, y + 9, 13, 13, WHITE, 1);
        text(ui.w - 22, y + 9, 0, .95f, 0xffe98a, 1, RIGHT, b ? best_text("", gm.record, b) : "-");
    }
}
/* One setting: its name, its value (dots for a scale) and an arrow either side. */
static void option(float y, const char *name, int o, const char *const *word)
{
    int v = sv.opt[o], d = 0, n = OPT_N[o]; float x = ui.w - 116;
    slab(10, y, ui.w - 20, 31, 10, 0x5a4ac4, 0x4b3cb0, 1); text_fit(19, y + 15, 0, 1.05f, x - 24, 0xe8e6ff, LEFT, name);
    if (button(x, y + 4, 22, 21, 0x7b6cf0, -1, 0, "<")) d = -1; if (button(ui.w - 37, y + 4, 22, 21, 0x7b6cf0, -1, 0, ">")) d = 1;
    if (word) text_fit((x + 22 + ui.w - 37) / 2, y + 15, 0, 1, 50, 0xffe98a, MID, word[v]);
    else for (int k = 0; k < n; k++) pic(A_DISC, x + 31 + (float)k * 9.6f, y + 15, k <= v ? 9 : 6, k <= v ? 9 : 6, k <= v ? 0xffc41e : 0x8f86d8, 1);
    if (d) { sv.opt[o] = (uint8_t)(word ? (v + d + n) % n : clampi(v + d, 0, n - 1)); gm.dirty = 1; if (o == O_POWERS) g.powers = sv.opt[o]; }
}
static void setup(void)
{
    static const char *const TAB[3] = { "MOVING", "GAME", "PLAYER" }, *const FLIP[2] = { "NORMAL", "FLIPPED" }, *const ONOFF[2] = { "OFF", "ON" }, *const ZOOM[3] = { "NEAR", "NORMAL", "FAR" }, *const RIVAL[3] = { "EASY", "NORMAL", "HARD" };
    int d; float w = (ui.w - 32) / 3; backdrop(); if (header("SETTINGS")) { if (gm.paused) { gm.paused = 0; go(S_PAUSE); gm.prev = gm.held; } else go(S_TITLE); return; }
    for (int k = 0; k < 3; k++) if (button(10 + (float)k * (w + 6), 48, w, 26, gm.tab == k ? 0xff8a2b : 0x5a5490, -1, 0, TAB[k])) { gm.tab = k; gm.reset = 0; }
    if (gm.tab == 0) {
        if (button(12, 88, ui.w / 2 - 18, 40, sv.tilt ? 0x5a5490 : 0x3fc463, A_HAND, 0, "DRAGGING")) { sv.tilt = 0; gm.dirty = 1; }
        if (button(ui.w / 2 + 6, 88, ui.w / 2 - 18, 40, sv.tilt ? 0x3fc463 : 0x5a5490, A_TILT, 0, "TILTING")) { sv.tilt = 1; gm.dirty = 1; }
        text_fit(ui.w / 2, 143, 0, .95f, ui.w - 24, 0xdcdcff, MID, sv.tilt ? "HOLD IT AS YOU LIKE, THEN TILT FROM THERE" : "PUT A FINGER ANYWHERE AND PULL");
        option(156, "DRAG SENSITIVITY", O_DRAG, 0); option(192, "TILT SENSITIVITY", O_TILT, 0); option(228, "TILT UP AND DOWN", O_FLIP, FLIP); option(264, "SHOW THE STICK", O_STICK, ONOFF);
        text_fit(ui.w / 2, 312, 0, .95f, ui.w - 24, 0xc3bcf5, MID, "MORE DOTS: A SMALLER MOVE IS ENOUGH"); text_fit(ui.w / 2, 326, 0, .95f, ui.w - 24, 0xc3bcf5, MID, "TO GO AT FULL SPEED");
    } else if (gm.tab == 1) {
        option(88, "CAMERA", O_ZOOM, ZOOM); option(124, "RIVALS", O_RIVALS, RIVAL); option(160, "POWER-UPS", O_POWERS, ONOFF); option(196, "SCREEN SHAKE", O_SHAKE, ONOFF); option(232, "NAMES ON HOLES", O_NAMES, ONOFF);
        text_fit(ui.w / 2, 284, 0, .95f, ui.w - 24, 0xc3bcf5, MID, "RIVALS CHANGE FROM THE NEXT ROUND");
        if (button(40, 330, ui.w - 80, 34, 0x2fa8ff, A_AGAIN, 0, "USUAL SETTINGS")) { for (int k = 0; k < N_OPTS; k++) sv.opt[k] = OPT_0[k]; g.powers = 1; gm.dirty = 1; }
    } else {
        text(ui.w / 2, 98, 0, 1.1f, 0xc3bcf5, 1, MID, "YOUR NAME"); arrows(112, 36, &d); if (d) { sv.name = (sv.name + d + 8) & 7; gm.dirty = 1; }
        panel(44, 112, ui.w - 88, 36, 0x4b3cb0); text(ui.w / 2, 130, 1, 1, WHITE, 1, MID, PLAYER[sv.name & 7]);
        if (gm.paused) { text_fit(ui.w / 2, 200, 0, 1, ui.w - 24, 0xc3bcf5, MID, "START OVER IS ON THE HOME SCREEN'S SETTINGS"); return; }
        if (gm.reset == 0) { if (button(40, 330, ui.w - 80, 34, 0xd9475c, A_AGAIN, 0, "START OVER")) gm.reset = 1; }
        else { text(ui.w / 2, 286, 0, 1.1f, WHITE, 1, MID, "ERASE COINS, HOLES"); text(ui.w / 2, 300, 0, 1.1f, WHITE, 1, MID, "AND RECORDS?"); if (button(14, 330, ui.w / 2 - 20, 34, 0xd9475c, -1, 0, "ERASE")) { fresh(); gm.dirty = 1; gm.reset = 0; demo(); return; } if (button(ui.w / 2 + 6, 330, ui.w / 2 - 20, 34, 0x3fc463, -1, 0, "KEEP")) gm.reset = 0; }
    }
}
static void paused(void)
{
    float y = ui.h / 2 - 116; fill(0, 0, ui.w, ui.h, 0x1a1050, 0x1a1050, .6f); layer();
    panel(28, y, ui.w - 56, 224, 0x4b3cb0); text(ui.w / 2, y + 22, 1, 1.2f, WHITE, 1, MID, "PAUSED");
    if (button(42, y + 44, ui.w - 84, 38, 0x3fc463, A_PLAY, 1, "RESUME")) { go(gm.prev == S_COUNT || g.t <= 0 ? S_COUNT : S_PLAY); return; }
    if (button(42, y + 92, ui.w - 84, 32, 0x7b6cf0, A_GEAR, 1, "SETTINGS")) { gm.held = gm.prev; gm.paused = 1; gm.tab = gm.reset = 0; go(S_SETUP); return; }
    if (button(42, y + 134, ui.w - 84, 32, 0x2fa8ff, A_AGAIN, 1, "RESTART")) { begin(); return; }
    if (button(42, y + 176, ui.w - 84, 32, 0xff5d7a, A_HOME, 1, sv.mode == HOLE && g.t > 5 ? "FINISH" : "QUIT")) { if (sv.mode == HOLE && g.t > 5) finish(); else { demo(); go(S_TITLE); } }
}
static void result(void)
{
    float in = ease_back(minf(1, gm.st * 2.2f)), y = 40 + (1 - in) * 60, q = clampf((gm.st - .5f) / .9f, 0, 1); static const char *const P[8] = { "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH" }; int n = 0, m = sv.mode, win = m == BATTLE ? gm.res_rank == 1 : m == JOURNEY ? gm.res_value > 0 : gm.res_stars > 0, next = m == JOURNEY && win && g.stage + 1 < N_CITIES;
    fill(0, 0, ui.w, ui.h, 0x1a1050, 0x1a1050, .55f);
    if (win) { pic(A_GLOW, ui.w / 2, y + 40, 260, 200, 0xffd23c, .5f); for (int k = 0; k < 26; k++) { float a = (float)k * 1.7f, px = (float)(k * 53 % 240) / 240 * ui.w + 8 * sine(gm.st * 2 + a), py = (float)((int)(gm.st * (50 + (float)(k * 17 % 40)) + (float)(k * 97 % 300)) % (int)(ui.h + 40)) - 20, s = 3.2f, c = cosine(gm.st * 5 + a), sn = sine(gm.st * 5 + a); r_quad_turn(px * ui.s, py * ui.s, c * s * ui.s, sn * s * ui.s, -sn * s * .65f * ui.s, c * s * .65f * ui.s, &ART[A_SOLID], hex(rainbow((float)(k % 6) / 6), 1)); } }
    layer();
    panel(18, y + 44, ui.w - 36, 246, 0x4b3cb0);
    if (m == JOURNEY) { text(ui.w / 2, y + 6, 1, 1.5f * in, win ? 0xffe14d : WHITE, 1, MID, win ? "CLEARED!" : "SO CLOSE!"); text(ui.w / 2, y + 30, 0, 1.1f, 0xcfd2ff, 1, MID, win ? str("WITH %d SECONDS LEFT", gm.res_value) : str("%d OF 3 GOALS REACHED", stage_done())); }
    else if (alone(m)) { static const char *const W[N_MODES] = { "", "", "TO SWALLOW THE LANDMARK", "OF THE PLACE EATEN", "GIANTS SWALLOWED", "COINS FOUND", "POINTS", "OF THE PLACE EATEN", "BEFORE TIME RAN OUT", "WISHES GRANTED" }; text(ui.w / 2, y + 6, 1, 1.5f * in, WHITE, 1, MID, best_text("", m, (int)((float)gm.res_value * maxf(q, .01f)))); text_fit(ui.w / 2, y + 30, 0, 1.1f, ui.w - 24, 0xcfd2ff, MID, W[m]); }
    else { text(ui.w / 2, y + 4, 1, 1.9f * in, win ? 0xffe14d : WHITE, 1, MID, win ? "YOU WIN!" : P[clampi(gm.res_rank - 1, 0, 7)]); text(ui.w / 2, y + 31, 0, 1.1f, 0xcfd2ff, 1, MID, MAP_NAME[sv.theme]); }
    for (int k = 0; k < 3; k++) { float s = k < gm.res_stars ? ease_back(clampf((gm.st - .5f - (float)k * .22f) * 4, 0, 1)) : 0; pic(A_STARO, ui.w / 2 + (float)(k - 1) * 42, y + 68 - (k == 1 ? 4 : 0), 36, 36, WHITE, 1); if (s > .05f) pic(A_STAR, ui.w / 2 + (float)(k - 1) * 42, y + 68 - (k == 1 ? 4 : 0), 38 * s, 38 * s, WHITE, 1); }
    text(32, y + 100, 0, 1.05f, 0xcfd2ff, 1, LEFT, "SCORE"); text(ui.w - 32, y + 100, 1, .95f, WHITE, 1, RIGHT, str("%d", (int)((ho[0].score - g.base) * q))); if (gm.res_best) text(110, y + 100.5f, 0, .75f, 0xffe14d, .7f + .3f * sine(gm.st * 7), MID, "NEW BEST!");
    text(32, y + 121, 0, 1.1f, 0xcfd2ff, 1, LEFT, "THINGS EATEN"); text(ui.w - 32, y + 121, 0, 1.2f, WHITE, 1, RIGHT, str("%d", (int)((float)ho[0].eaten * q)));
    text(32, y + 140, 0, 1.1f, 0xcfd2ff, 1, LEFT, alone(sv.mode) ? "BEST COMBO" : "HOLES SWALLOWED"); text(ui.w - 32, y + 140, 0, 1.2f, WHITE, 1, RIGHT, str("%d", alone(sv.mode) ? g.best_combo : ho[0].kills));
    pic(A_COIN, 41, y + 163, 20, 20, WHITE, 1); text(54, y + 163, 1, .9f, 0xffe98a, 1, LEFT, str("+%d", (int)((float)gm.res_coins * q)));
    { int l = player_level(), a = l > 1 ? xp_for(l - 1) : 0; pic(A_STAR, 129, y + 163, 22, 22, WHITE, 1); text(142, y + 157, 0, .9f, WHITE, 1, LEFT, str("LEVEL %d", l)); bar(142, y + 163, 67, 9, (float)(sv.xp - a) / (float)(xp_for(l) - a) * q, 0x57d08a); }
    for (int i = 0; i < 3; i++) n += sv.goal[i].done;
    if (gm.res_open) { text_fit(ui.w / 2, y + 186, 0, 1.15f, ui.w - 56, 0xa8f27a, MID, MAP_NAME[PLACE[g.stage + 1]]); text(ui.w / 2, y + 199, 0, .95f, 0xa8f27a, 1, MID, "IS OPEN NOW!"); }
    else if (gm.res_day) text(ui.w / 2, y + 190, 0, 1.05f, 0xffe98a, 1, MID, "TODAY'S TWIST: +100");
    else if (gm.res_level) text(ui.w / 2, y + 190, 0, 1.1f, 0xa8f27a, 1, MID, "LEVEL UP! +25 COINS");
    else if (n) text_fit(ui.w / 2, y + 190, 0, 1.05f, ui.w - 56, 0xffc27a, MID, "GOAL REACHED! CLAIM IT AT HOME");
    if (gm.st > .6f) {
        if (button(30, y + 210, ui.w - 60, 38, 0x3fc463, next ? A_PLAY : A_AGAIN, 1, next ? "NEXT PLACE" : "AGAIN")) { if (next) sv.theme = PLACE[g.stage + 1]; begin(); return; }
        if (button(30, y + 256, ui.w - 60, 26, 0x2fa8ff, A_HOME, 0, "HOME")) { demo(); go(S_TITLE); }
    }
}

const gc_list *gc_frame(const gc_input *in)
{
    static gc_list out; float dt; uint32_t gap = in->ms - gm.last_ms; int steps = 0, city, keep;
    if (!gm.frame++) gap = 16;
    gm.last_ms = in->ms;
    if (gap > 1500) { gc_pause(); gap = 16; }
    dt = (float)mini((int)gap, 100) * .001f; gm.t += dt; if (gm.t > 3600) gm.t -= 3600; gm.st += dt;
    r_begin(in->w, in->h, gm.cfg.max_tris);
    ui.s = minf(r_w / 240.f, r_h / 432.f); ui.w = r_w / ui.s; ui.h = r_h / ui.s; ui.nq = ui.nt = 0;
    ui.was = ui.down; ui.down = in->down; ui.tap = 0;
    if (ui.down) { ui.x = in->x; ui.y = in->y; if (!ui.was) { ui.px = ui.x; ui.py = ui.y; } } else if (ui.was) ui.tap = 1;
    if (gm.show > 0) gm.show = maxf(0, gm.show - dt); else if (gm.show < 0) gm.show = minf(0, gm.show + dt);

    feel(in, dt); controls(in);
    city = gm.screen < S_SKINS;
    if (city && gm.screen != S_PAUSE && gm.screen != S_COUNT) {
        float rate = gm.screen == S_OVER ? .3f : 1;
        gm.acc += dt * rate; steps = mini(6, (int)(gm.acc / STEP)); gm.acc -= (float)steps * STEP; if (gm.acc > STEP) gm.acc = 0;
        for (int s = 0; s < steps; s++) step_world();
        if (gm.screen == S_PLAY) {
            int m = sv.mode; g.left += (timed(m) ? -1.f : 1.f) * (float)steps * STEP;
            if ((timed(m) && g.left <= 0) || (m == BATTLE && (is_out() || still_in() <= 1)) || (m == JOURNEY && stage_done() == 3) || (m == ULTIMATE && g.end > 0 && g.end < .01f) || (alone(m) && m != ULTIMATE && g.gone >= g.total * .985f)) { g.left = maxf(0, g.left); finish(); }
        } else if (gm.screen == S_TITLE) { gm.menu_t += dt; if (gm.menu_t > 50) demo(); }
        else if (gm.screen == S_OVER && gm.st > 1.5f) go(S_RESULT);
    }
    if (gm.screen == S_COUNT && gm.st > 2.7f) go(S_PLAY);
    /* the interface comes last but its room is kept: most screens need far less than this */
    keep = gm.screen == S_TITLE ? 730 : gm.screen == S_RESULT ? 660 : gm.screen == S_PAUSE ? 640 : 410;
    if (gm.ui_screen == gm.screen + 1) keep = mini(keep, gm.ui_tris + 110);          /* what it took last time, and some more */
    if (city) { view(dt); draw_city(keep, g.playing && ho[0].alive ? 0 : gm.lead); }
    gm.ui_tris = r_tris; gm.ui_lost = r_lost; gm.ui_screen = gm.screen + 1;
    r_state(TEX_ART, 1, 0);
    switch (gm.screen) {
    case S_TITLE: title(); break;
    case S_COUNT: { int m = sv.mode, n = 3 - (int)(gm.st / .9f); float q = gm.st / .9f - (float)(int)(gm.st / .9f); hud(); layer(); text(ui.w / 2, ui.h * .36f, 1, 3.4f * (.7f + .3f * ease_back(minf(1, q * 3))), 0xffe14d, minf(1, (1 - q) * 4), MID, str("%d", maxi(1, n)));
        if (m == JOURNEY) { float y = ui.h * .5f; slab(ui.w / 2 - 94, y, 188, 82, 12, 0x5a4ac4, 0x3d2fa0, .95f); text(ui.w / 2, y + 13, 0, 1.1f, 0xffe98a, 1, MID, MAP_NAME[sv.theme]); for (int i = 0; i < 3; i++) { int q = STAGE[g.stage].kind[i], c = STAGE[g.stage].n[i]; pic(A_GOAL, ui.w / 2 - 80, y + 31 + (float)i * 17, 15, 15, WHITE, 1); text_fit(ui.w / 2 - 68, y + 31 + (float)i * 17, 0, 1.05f, 154, WHITE, LEFT, q == Q_SIZE ? str(GOAL_TEXT[q], c) : eat_text(word_of(q), c)); } }
        else { slab(ui.w / 2 - 88, ui.h * .5f, 176, 42, 12, MODE_C[m], mixhex(MODE_C[m], INK, .35f), .95f); text_fit(ui.w / 2, ui.h * .5f + 14, 1, .95f, 160, WHITE, MID, MODE_NAME[m]); text_fit(ui.w / 2, ui.h * .5f + 30, 0, .95f, 162, WHITE, MID, MODE_HINT[m]); }
        break; }
    case S_PLAY: hud(); if (g.t < .7f) { layer(); text(ui.w / 2, ui.h * .36f, 1, 2.6f + g.t, 0x8bf27a, 1 - g.t / .7f, MID, "GO!"); } break;
    case S_PAUSE: hud(); layer(); paused(); break;
    case S_OVER: hud(); layer(); { float q = ease_back(minf(1, gm.st * 2.5f)); fill(0, ui.h * .38f - 34 * q, ui.w, 68 * q, 0x2a1b78, 0x2a1b78, .7f); text(ui.w / 2, ui.h * .38f, 1, 1.7f * q, 0xffe14d, 1, MID, gm.res_out ? "SWALLOWED!" : sv.mode == JOURNEY && gm.res_value ? "CLEARED!" : sv.mode == ULTIMATE ? "WHAT A GULP!" : sv.mode == HOLE ? "ALL DONE!" : g.left > 0 ? "WINNER!" : "TIME'S UP!"); } break;
    case S_RESULT: result(); break;
    case S_SKINS: skins(); break;
    case S_GOALS: goals(); break;
    case S_STATS: stats(); break;
    default: setup(); break;
    }
    layer();
    gm.ui_tris = r_tris - gm.ui_tris; gm.ui_lost = r_lost - gm.ui_lost;
    out.v = rv; out.i = ri; out.d = rd; out.nv = r_nv; out.ni = r_ni; out.nd = r_nd;
    out.clear[0] = (PIT >> 16) / 255.f; out.clear[1] = (PIT >> 8 & 255) / 255.f; out.clear[2] = (PIT & 255) / 255.f;
    return &out;
}
