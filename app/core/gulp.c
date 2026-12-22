/* gulp.c: Gulp City. This file is the game's rules around the city: screens, rounds, goals,
 * rewards and the save. It includes the rest, so it is all there is to compile. */
#include "gulp.h"
#include "assets.h"
#include "r.h"
#include "world.h"
#include "scene.h"
#include "ui.h"

enum { S_TITLE, S_COUNT, S_PLAY, S_PAUSE, S_OVER, S_RESULT, S_SKINS, S_GOALS, S_STATS, S_SETUP };
enum { Q_PEOPLE, Q_CARS, Q_TREES, Q_HOMES, Q_TOWERS, Q_SCORE, Q_HOLES, Q_WINS, Q_SIZE, Q_ROUNDS, N_QUESTS };
typedef struct { uint8_t kind, level, done, pad; int32_t have, want; } goal_t;
#define SAVE_MAGIC 0x59544347u          /* "GCTY" */
typedef struct {
    uint32_t magic, stamp; uint16_t size, version; uint32_t owned;
    int32_t coins, xp, best[N_MODES][4], games, wins, eaten, kills, top_score, skin, mode, theme, tilt, name, seen, goal_n;
    uint8_t stars[4]; goal_t goal[3];
    uint32_t sum;
} save_t;
static save_t sv, sv_out;
static struct {
    gc_config cfg; int screen, prev, dirty, uploads; uint32_t last_ms, seed; float acc, st, t;   /* st: seconds on this screen */
    float cx, cz, across, menu_t, jx, jy, now[3], rest[3]; int joy, felt, lead, beeped;
    int res_coins, res_xp, res_rank, res_pct, res_stars, res_level, res_best, goal_was[3], reset; float show; uint32_t frame; int ui_tris, ui_screen, ui_lost;
} gm;
static uint16_t tex_px[ATLAS_W * ATLAS_H];

/* ---- the save ---- */
static uint32_t sum_of(const void *p, int n) { const uint8_t *b = p; uint32_t h = 2166136261u; for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }
#define SUM_LEN ((int)(sizeof(save_t) - 4))
static int save_good(const void *p, int n)
{
    save_t t; uint8_t *d = (uint8_t *)&t; const uint8_t *s = p;
    if (!p || n != (int)sizeof t) return 0;
    for (int i = 0; i < n; i++) d[i] = s[i];
    return t.magic == SAVE_MAGIC && t.version == 1 && t.size == sizeof t && t.sum == sum_of(&t, SUM_LEN);
}
uint32_t gc_save_stamp(const void *p, int n) { save_t t; uint8_t *d = (uint8_t *)&t; const uint8_t *s = p; if (!save_good(p, n)) return 0; for (int i = 0; i < n; i++) d[i] = s[i]; return t.stamp ? t.stamp : 1; }
const void *gc_save(int *n)
{
    if (!gm.dirty) return 0;
    gm.dirty = 0; sv.stamp++; sv.magic = SAVE_MAGIC; sv.version = 1; sv.size = sizeof sv; sv.sum = sum_of(&sv, SUM_LEN);
    sv_out = sv; *n = sizeof sv_out; return &sv_out;
}

/* ---- levels and goals ---- */
static int xp_for(int l) { return 60 * l + 25 * l * (l - 1); }      /* total to reach level l + 1, l >= 1 */
static int player_level(void) { int l = 1; while (l < 50 && sv.xp >= xp_for(l)) l++; return l; }
static const uint8_t MAP_LEVEL[4] = { 1, 2, 4, 6 };
static const char *const MAP_NAME[4] = { "DOWNTOWN", "SUNNY BAY", "SNOWVILLE", "NEON NIGHT" };
static const char *const MODE_NAME[N_MODES] = { "CLASSIC", "BATTLE", "SOLO" };
static const char *const MODE_HINT[N_MODES] = { "BIGGEST AFTER 2 MINUTES WINS", "LAST HOLE STANDING WINS", "EAT AS MUCH AS YOU CAN" };
static const char *const PLAYER[8] = { "YOU", "ACE", "BOSS", "CAPTAIN", "GULPER", "LEGEND", "NINJA", "TURBO" };
static const char *const GOAL_TEXT[N_QUESTS] = { "EAT %d PEOPLE", "EAT %d VEHICLES", "EAT %d TREES", "EAT %d HOMES", "EAT %d TOWERS", "SCORE %d IN A ROUND", "SWALLOW %d HOLES", "WIN %d ROUNDS", "REACH SIZE %d", "PLAY %d ROUNDS" };
static int goal_pay(const goal_t *q) { return 40 + 20 * q->level; }
static void new_goal(int i)
{
    static const uint16_t W[N_QUESTS][4] = { { 25, 60, 120, 200 }, { 12, 30, 60, 100 }, { 25, 60, 120, 200 }, { 6, 15, 30, 50 }, { 3, 8, 16, 30 }, { 500, 1200, 2200, 3200 }, { 2, 5, 10, 16 }, { 1, 2, 4, 6 }, { 6, 8, 10, 12 }, { 2, 4, 6, 10 } };
    uint32_t r = (uint32_t)(++sv.goal_n) * 2654435761u + (uint32_t)gm.cfg.day * 97u; int k = (int)(r >> 16) % N_QUESTS, clash, l = mini(3, player_level() / 4);
    do { clash = 0; for (int j = 0; j < 3; j++) if (j != i && sv.goal[j].want && sv.goal[j].kind == k) clash = 1; if (clash) k = (k + 1) % N_QUESTS; } while (clash);
    sv.goal[i] = (goal_t){ .kind = (uint8_t)k, .level = (uint8_t)l, .want = W[k][l] };
}
static int eaten(int from_kind)
{
    const int *c = g.count;
    switch (from_kind) {
    case Q_PEOPLE: return c[M_PERSON];
    case Q_CARS: return c[M_CAR] + c[M_VAN] + c[M_BUS] + c[M_TRUCK];
    case Q_TREES: return c[M_TREE] + c[M_PINE] + c[M_PALM] + c[M_BUSH] + c[M_XMAS];
    case Q_HOMES: return c[M_HOUSE] + c[M_VILLA] + c[M_CABIN] + c[M_IGLOO];
    case Q_TOWERS: return c[M_APART] + c[M_BRICK] + c[M_OFFICE] + c[M_NEON] + c[M_TOWER] + c[M_SKY];
    case Q_SCORE: return (int)ho[0].score; case Q_HOLES: return ho[0].kills; case Q_SIZE: return ho[0].level + 1;
    default: return 0; }
}
static int goal_now(int i)              /* progress including the round being played */
{
    const goal_t *q = &sv.goal[i]; int e = eaten(q->kind);
    return q->kind == Q_SCORE || q->kind == Q_SIZE ? maxi(q->have, e) : q->have + e;
}

/* ---- moving between screens ---- */
static void go(int s) { gm.prev = gm.screen; gm.screen = s; gm.st = 0; ui.px = ui.py = -999; ui.tap = 0; }
static uint32_t reseed(void) { gm.seed = gm.seed * 1664525u + 1013904223u + gm.last_ms; return gm.seed | 1; }
static void demo(void) { start_round(CLASSIC, sv.theme, sv.skin, "", 8, reseed(), 1); gm.lead = 0; gm.cx = ho[0].x; gm.cz = ho[0].z; gm.across = 26; for (int i = 0; i < NHOLES; i++) give(i, 90 + 60 * (float)i); gm.menu_t = 0; }
static void begin(void)
{
    start_round(sv.mode, sv.theme, sv.skin, PLAYER[sv.name & 7], (float)player_level(), reseed(), 0);
    gm.cx = ho[0].x; gm.cz = ho[0].z; gm.across = 34; gm.acc = 0; gm.joy = 0;
    for (int i = 0; i < 3; i++) gm.goal_was[i] = 0;
    go(S_COUNT);
}
static void finish(void)
{
    int rank = sv.mode == BATTLE && !ho[0].alive ? g.alive + 1 : ho[0].rank, score = (int)ho[0].score, was = player_level();
    if (sv.mode == SOLO) rank = 1;
    if (sv.mode == BATTLE && ho[0].alive && g.alive == 1) rank = 1;
    g.over = 1;
    gm.res_rank = rank; gm.res_pct = (int)(100.f * g.gone / maxf(1, g.total)); if (gm.res_pct > 100) gm.res_pct = 100;
    gm.res_stars = sv.mode == SOLO ? (gm.res_pct >= 10) + (gm.res_pct >= 20) + (gm.res_pct >= 30) : rank == 1 ? 3 : rank <= 3 ? 2 : rank <= 5;
    gm.res_coins = score / 25 + (sv.mode == SOLO ? gm.res_stars * 15 : rank == 1 ? 60 : rank == 2 ? 35 : rank == 3 ? 20 : 5);
    gm.res_xp = 15 + score / 20 + gm.res_stars * 12;
    gm.res_best = (sv.mode == SOLO ? gm.res_pct : score) > sv.best[sv.mode][sv.theme];
    if (gm.res_best) sv.best[sv.mode][sv.theme] = sv.mode == SOLO ? gm.res_pct : score;
    if (sv.mode == SOLO) sv.stars[sv.theme] = (uint8_t)maxi(sv.stars[sv.theme], gm.res_stars);
    for (int i = 0; i < 3; i++) {
        goal_t *q = &sv.goal[i]; int h = goal_now(i);
        if (q->kind == Q_WINS) h = q->have + (rank == 1 && sv.mode != SOLO); if (q->kind == Q_ROUNDS) h = q->have + 1;
        q->have = mini(h, q->want); q->done = q->have >= q->want;
    }
    sv.coins = mini(999999, sv.coins + gm.res_coins); sv.xp += gm.res_xp; sv.games++; sv.wins += rank == 1 && sv.mode != SOLO; sv.eaten += ho[0].eaten; sv.kills += ho[0].kills; sv.top_score = maxi(sv.top_score, score); sv.seen = 1;
    gm.res_level = player_level() > was ? player_level() : 0; gm.show = 0; gm.dirty = 1;
    go(S_OVER);
}
static void fresh(void)
{
    uint32_t stamp = sv.stamp; sv = (save_t){ 0 }; sv.stamp = stamp; sv.owned = 1; sv.coins = 40;
    for (int i = 0; i < 3; i++) new_goal(i);
}
void gc_init(const gc_config *c, const void *save, int size)
{
    gm = (__typeof__(gm)){ 0 }; ui = (__typeof__(ui)){ 0 }; g = (__typeof__(g)){ 0 };
    gm.cfg = *c; gm.seed = c->seed;
    if (save_good(save, size)) {
        uint8_t *d = (uint8_t *)&sv; const uint8_t *s = save; for (int i = 0; i < size; i++) d[i] = s[i];
        /* the sum says it is what was written; this keeps an older or odd one from reaching past the tables */
        sv.owned |= 1; sv.skin = clampi(sv.skin, 0, N_SKINS - 1); if (!(sv.owned >> sv.skin & 1)) sv.skin = 0;
        sv.mode = clampi(sv.mode, 0, N_MODES - 1); sv.theme = clampi(sv.theme, 0, 3); sv.coins = clampi(sv.coins, 0, 999999); sv.xp = maxi(0, sv.xp);
        for (int i = 0; i < 3; i++) if (sv.goal[i].kind >= N_QUESTS || sv.goal[i].want <= 0 || sv.goal[i].level > 3) new_goal(i);
    } else { sv.stamp = 0; fresh(); }
    if (player_level() < MAP_LEVEL[sv.theme]) sv.theme = 0;
    demo(); gm.screen = S_TITLE;
}
void gc_pause(void) { if (gm.screen == S_PLAY || gm.screen == S_COUNT) go(S_PAUSE); }

/* ---- pictures ---- */
const uint16_t *gc_texture(int id, int *w, int *h, int *alpha)
{
    static const uint8_t *const SRC[8] = { GROUND0, GROUND1, GROUND2, GROUND3, WORLD0, WORLD1, UI_TEX, ART_TEX };
    int half = (id >= TEX_GROUND_S && id < TEX_WORLD) || (id >= TEX_WORLD_S && id < TEX_UI), n = 0, a = id >= TEX_UI;
    const uint8_t *s = SRC[id < 4 ? id : id < 8 ? id - 4 : id < 10 ? id - 4 : id < 12 ? id - 6 : id - 6];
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
    *x = (n[0] - r[0]) / .26f; *y = (n[1] * r[2] - n[2] * r[1]) / .26f; l = root(*x * *x + *y * *y);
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
        if (l < 3) h->dx = h->dz = 0; else { float k = minf(1, l / 20) / l; h->dx = dx * k; h->dz = dy * k; }
    } else { gm.joy = 0; if (!(sv.tilt && in->has_tilt)) h->dx = h->dz = 0; }
}
static void view(float dt)
{
    int f = 0; float want, k = minf(1, dt * 4.5f), look, pitch = 1.04f, sh = 0;
    if (gm.screen == S_TITLE || !g.playing) { int b = 0; for (int i = 1; i < n_ho; i++) if (ho[i].alive && (!ho[b].alive || ho[i].score > ho[b].score)) b = i; if (!ho[gm.lead].alive || ho[b].score > ho[gm.lead].score * 1.3f) gm.lead = b; f = gm.lead; k *= .35f; }
    else if (!ho[0].alive && ho[0].by) f = ho[0].by;
    want = 13.5f + ho[f].r * 5.3f; if (gm.screen == S_COUNT) want += 5 * maxf(0, 1.6f - gm.st);
    gm.across = lerpf(gm.across, want, minf(1, dt * 2.2f));
    look = .16f; gm.cx = lerpf(gm.cx, ho[f].x + ho[f].vx * look, k); gm.cz = lerpf(gm.cz, ho[f].z + ho[f].vz * look, k);
    if (g.shake_big > 0 && g.playing) sh = (float)g.shake_big * .0022f * gm.across;
    camera(gm.cx + sh * sine(gm.t * 71), gm.cz + sh * sine(gm.t * 57), gm.across, pitch, gm.screen == S_TITLE ? .02f : -.03f);
}
static void names(void)
{
    int top = 0; for (int i = 0; i < n_ho; i++) if (ho[i].rank == 1) top = i;
    for (int i = 0; i < n_ho; i++) {
        const hole_t *h = &ho[i]; float x, y;
        if (!h->alive || !to_screen(h->x, 0, h->z - h->r * 1.22f, &x, &y)) continue;
        x /= ui.s; y = y / ui.s - 7;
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
static void hud(void)
{
    const hole_t *h = &ho[0]; int lv = h->level, secs = (int)(g.left + .999f); float f = lv + 1 < LEVELS ? (h->score - (float)LEVEL_P[lv]) / (float)(LEVEL_P[lv + 1] - LEVEL_P[lv]) : 1, y;
    names();
    for (int i = 0; i < 8; i++) if (pop[i].t < .9f && pop[i].pts) {
        float x, py, q = pop[i].t / .9f, k = (pop[i].big ? 1.25f : .8f) * (pop[i].big ? ease_back(minf(1, pop[i].t * 6)) : .75f + .25f * ease_back(minf(1, pop[i].t * 8)));
        if (to_screen(pop[i].x, 0, pop[i].z, &x, &py)) text(x / ui.s, py / ui.s + 8 - 20 * ease_out(q), 1, k, pop[i].big == 2 ? 0xff8fd0 : pop[i].big ? 0xffd23c : WHITE, minf(1, (1 - q) * 3), MID, str("+%d", pop[i].pts));
    }
    /* time */
    { int hot = secs <= 10 && g.left > 0; float k = hot ? 1.1f + .12f * (1 - (g.left - (float)(int)g.left)) : 1; slab(ui.w / 2 - 33, 5, 66, 25, 12, INK, INK, .72f); pic(A_CLOCK, ui.w / 2 - 21, 17.5f, 17, 17, WHITE, 1); text(ui.w / 2 + 9, 17, 1, k * .86f, hot ? 0xff7a6e : WHITE, 1, MID, clock_text(g.left)); }
    /* standings */
    y = 8;
    if (n_ho > 1) {
        int shown = 0;
        slab(4, 5, 76, 45, 8, INK, INK, .55f);
        for (int r = 1; r <= n_ho && shown < 3; r++) for (int i = 0; i < n_ho; i++) if (ho[i].rank == r && (r <= 2 || (ho[0].rank <= 3 ? r == 3 : !i))) {
            uint32_t c = i ? WHITE : 0xffe14d; text(9, y + 5, 0, .84f, c, 1, LEFT, str("%d", r)); text_fit(17, y + 5, 0, .84f, 38, c, LEFT, ho[i].name); text(76, y + 5, 0, .84f, c, 1, RIGHT, str("%d", (int)ho[i].score)); y += 13.4f; shown++;
        }
        if (sv.mode == BATTLE) { pic(A_HOLE, 15, 61, 17, 17, WHITE, 1); text(26, 61, 0, 1, WHITE, 1, LEFT, str("%d LEFT", g.alive)); }
    } else { slab(4, 5, 62, 25, 12, INK, INK, .72f); pic(A_MAP, 17, 17.5f, 17, 17, WHITE, 1); text(29, 17, 1, .8f, WHITE, 1, LEFT, str("%d%", (int)(100.f * g.gone / maxf(1, g.total)))); }
    if (button(ui.w - 31, 6, 25, 23, 0x5b64a8, A_PAUSE, 0, 0)) go(S_PAUSE);
    /* size */
    slab(8, ui.h - 25, ui.w - 16, 19, 9.5f, INK, INK, .72f);
    text(17, ui.h - 15.5f, 0, 1, WHITE, 1, LEFT, str("SIZE %d", lv + 1)); bar(61, ui.h - 21, ui.w - 118, 11, f, 0xff4fa3); text(ui.w - 15, ui.h - 15.5f, 0, 1, 0xffe14d, 1, RIGHT, str("%d", (int)h->score));
    if (g.level_up > 0) { float q = 1.6f - g.level_up; text(ui.w / 2, ui.h * .3f - 8 * ease_out(q), 1, 1.15f * ease_back(minf(1, q * 4)), 0xffe14d, minf(1, g.level_up * 3), MID, "BIGGER!"); }
    else if (g.feed_t > 0) { const hole_t *a = &ho[g.feed_a], *b = &ho[g.feed_b]; float q = minf(1, g.feed_t * 2); text(ui.w / 2, 84, 0, 1, g.feed_a == 0 ? 0xffe14d : WHITE, q, MID, a->name); text(ui.w / 2, 97, 0, .9f, g.feed_b == 0 ? 0xff8f80 : 0xd5dcff, q, MID, "SWALLOWED"); text(ui.w / 2, 110, 0, 1, g.feed_b == 0 ? 0xff8f80 : WHITE, q, MID, b->name); }
    for (int i = 0; i < 3; i++) if (gm.screen == S_PLAY && !sv.goal[i].done && sv.goal[i].kind != Q_WINS && sv.goal[i].kind != Q_ROUNDS && !gm.goal_was[i] && goal_now(i) >= sv.goal[i].want) { gm.goal_was[i] = 1; gm.show = 2.4f; }
    if (gm.show > 0 && gm.screen == S_PLAY) { float q = minf(1, minf(gm.show * 3, (2.4f - gm.show) * 5)); slab(ui.w / 2 - 62, ui.h - 56 + 20 * (1 - q), 124, 23, 11, 0x37b26a, 0x24935a, q); pic(A_GOAL, ui.w / 2 - 45, ui.h - 44.5f + 20 * (1 - q), 18, 18, WHITE, q); text(ui.w / 2 + 9, ui.h - 45 + 20 * (1 - q), 0, 1.1f, WHITE, q, MID, "GOAL REACHED!"); }
    if (gm.joy) { pic(A_RING, gm.jx, gm.jy, 74, 74, WHITE, .28f); pic(A_DISC, gm.jx + h->dx * 24, gm.jy + h->dz * 24, 30, 30, WHITE, .4f); }
    if (!h->alive && sv.mode != BATTLE && gm.screen == S_PLAY) { fill(0, 0, ui.w, ui.h, 0x3a0f3f, 0x3a0f3f, .35f); layer(); text(ui.w / 2, ui.h * .42f, 1, 1.1f, 0xff8f80, 1, MID, "SWALLOWED!"); text(ui.w / 2, ui.h * .42f + 24, 0, 1.1f, WHITE, 1, MID, str("BACK IN %d", (int)(h->back + .99f))); }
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
static void title(void)
{
    float bob = sine(gm.t * 1.7f) * 2, in = ease_back(minf(1, gm.st * 1.8f)), y = ui.h - 226; int d, ready = 0, locked = player_level() < MAP_LEVEL[sv.theme];
    for (int i = 0; i < 3; i++) ready += sv.goal[i].done;
    fill(0, 0, ui.w, 170, 0x2a1b78, 0x2a1b78, .0f); fill(0, y - 40, ui.w, 80, 0x2a1b78, 0x2a1b78, 0);
    badge(); purse(19);
    pic(A_LOGO, ui.w / 2, 94 + bob, 212 * in, 94 * in, WHITE, 1);
    /* mode */
    arrows(y, 38, &d); if (d) { sv.mode = (sv.mode + d + N_MODES) % N_MODES; gm.dirty = 1; }
    panel(44, y, ui.w - 88, 38, 0x4b3cb0); pic(sv.mode == CLASSIC ? A_CROWN : sv.mode == BATTLE ? A_SKULL : A_STAR, 62, y + 14, 22, 22, WHITE, 1); text(78, y + 13.5f, 1, .95f, WHITE, 1, LEFT, MODE_NAME[sv.mode]); text_fit(ui.w / 2, y + 29, 0, .85f, ui.w - 98, 0xcfd2ff, MID, MODE_HINT[sv.mode]);
    /* city */
    y += 48; arrows(y, 38, &d); if (d) { sv.theme = (sv.theme + d + 4) % 4; gm.dirty = 1; demo(); locked = player_level() < MAP_LEVEL[sv.theme]; }
    panel(44, y, ui.w - 88, 38, locked ? 0x4a4670 : 0x2d86c9); pic(locked ? A_LOCK : A_MAP, 60, y + 14, 21, 21, WHITE, 1); text_fit(74, y + 13.5f, 1, .95f, ui.w - 124, WHITE, LEFT, MAP_NAME[sv.theme]);
    { int b = sv.best[sv.mode][sv.theme]; text(ui.w / 2, y + 29, 0, .85f, 0xe3f3ff, 1, MID, locked ? str("REACH LEVEL %d TO UNLOCK", MAP_LEVEL[sv.theme]) : b ? str(sv.mode == SOLO ? "BEST %d%" : "BEST %d", b) : "NEW CITY"); }
    if (sv.mode == SOLO && !locked) for (int k = 0; k < 3; k++) pic(k < sv.stars[sv.theme] ? A_STAR : A_STARO, ui.w - 76 + (float)k * 9, y + 29, 11, 11, WHITE, 1);
    /* play */
    y += 50; { float p = locked ? 0 : 1.5f * sine(gm.t * 4); if (button(40 - p, y - p * .5f, ui.w - 80 + 2 * p, 46 + p, locked ? 0x77739c : 0x3fc463, locked ? A_LOCK : A_PLAY, 1, locked ? "LOCKED" : "PLAY") && !locked) { begin(); return; } }
    y += 62;
    { float w = (ui.w - 24 - 24) / 4, x = 12; static const uint32_t C[4] = { 0xff4fa3, 0xff8a2b, 0x2fa8ff, 0x7b6cf0 }; static const uint8_t I[4] = { A_HOLE, A_GOAL, A_CUP, A_GEAR };
      for (int k = 0; k < 4; k++, x += w + 8) { if (button(x, y, w, 40, C[k], I[k], 0, 0)) { go(S_SKINS + k); gm.reset = 0; return; } if (k == 1 && ready) { pic(A_DISC, x + w - 3, y + 2, 17, 17, INK, 1); pic(A_DISC, x + w - 3, y + 2, 13, 13, 0xff3b4e, 1); text(x + w - 3, y + 1.6f, 0, .9f, WHITE, 1, MID, str("%d", ready)); } } }
}
static void skins(void)
{
    float w = (ui.w - 16 - 18) / 4, h = minf(78, (ui.h - 60 - 30) / 4), y0 = 48;
    backdrop(); if (header("HOLES")) { go(S_TITLE); return; } purse(23);
    for (int k = 0; k < N_SKINS; k++) {
        float x = 8 + (float)(k & 3) * (w + 6), y = y0 + (float)(k >> 2) * (h + 6); int own = sv.owned >> k & 1, on = sv.skin == k, can = sv.coins >= SKIN[k].price;
        slab(x, y, w, h, 9, on ? 0xffe14d : 0x7a68e0, on ? 0xffb62e : 0x4b3cb0, 1);
        pic(A_DISC, x + w / 2, y + h * .4f, 34, 28, PIT, 1);
        if (on) pic(A_CHECK, x + w - 9, y + 9, 17, 17, WHITE, 1); else if (!own) { pic(A_COIN, x + 12, y + h - 9, 13, 13, WHITE, 1); text(x + w / 2 + 6, y + h - 9, 0, .85f, can ? 0xffe98a : 0xb9b2e8, 1, MID, str("%d", SKIN[k].price)); }
        text_fit(x + w / 2, y + h - (own ? 11 : 20), 0, .85f, w - 6, WHITE, MID, SKIN[k].name);
        if (hit(x, y, w, h)) { if (own) { sv.skin = k; gm.dirty = 1; } else if (can) { sv.coins -= SKIN[k].price; sv.owned |= 1u << k; sv.skin = k; gm.dirty = 1; gm.show = 1; } else gm.show = -1; }
    }
    r_state(TEX_WORLD, 1, 0);
    for (int k = 0; k < N_SKINS; k++) skin_pic(k, 8 + (float)(k & 3) * (w + 6) + w / 2, y0 + (float)(k >> 2) * (h + 6) + h * .4f, 15 * (sv.skin == k ? 1 + .06f * sine(gm.t * 5) : 1), gm.t, 12);
    r_state(TEX_ART, 1, 0);
    if (gm.show < 0) text(ui.w / 2, ui.h - 12, 0, 1.1f, 0xffb0a0, minf(1, -gm.show * 3), MID, "NOT ENOUGH COINS YET"); else if (gm.show > 0) text(ui.w / 2, ui.h - 12, 0, 1.1f, 0xffe98a, minf(1, gm.show * 3), MID, "NEW HOLE!"); else text(ui.w / 2, ui.h - 12, 0, .9f, 0xc3bcf5, 1, MID, "TAP TO WEAR OR BUY");
}
static void goals(void)
{
    static const uint8_t IC[N_QUESTS] = { A_HAND, A_GOAL, A_GOAL, A_HOME, A_MAP, A_STAR, A_HOLE, A_CUP, A_HOLE, A_PLAY };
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
static void row(float y, const char *t, const char *v) { slab(12, y, ui.w - 24, 23, 9, 0x5a4ac4, 0x4b3cb0, 1); text(22, y + 11.5f, 0, 1.05f, 0xdcdcff, 1, LEFT, t); text(ui.w - 22, y + 11.5f, 0, 1.1f, 0xffe98a, 1, RIGHT, v); }
static void stats(void)
{
    float y = 50; int n = 0; backdrop(); if (header("RECORDS")) { go(S_TITLE); return; }
    for (int k = 0; k < N_SKINS; k++) n += sv.owned >> k & 1;
    row(y, "ROUNDS PLAYED", str("%d", sv.games)); row(y += 27, "WINS", str("%d", sv.wins)); row(y += 27, "BEST SCORE", str("%d", sv.top_score)); row(y += 27, "THINGS EATEN", str("%d", sv.eaten)); row(y += 27, "HOLES SWALLOWED", str("%d", sv.kills)); row(y += 27, "HOLES OWNED", str(str("%d / %%d", n), N_SKINS));
    y += 34; text(16, y + 4, 0, 1.05f, 0xc3bcf5, 1, LEFT, "BEST"); text(140, y + 4, 0, .8f, 0xc3bcf5, 1, RIGHT, "CLASSIC"); text(185, y + 4, 0, .8f, 0xc3bcf5, 1, RIGHT, "BATTLE"); text(224, y + 4, 0, .8f, 0xc3bcf5, 1, RIGHT, "SOLO"); y += 14;
    for (int k = 0; k < 4; k++, y += 27) { slab(12, y, ui.w - 24, 23, 9, 0x2d86c9, 0x2470b0, 1); text(20, y + 11.5f, 0, .9f, WHITE, 1, LEFT, MAP_NAME[k]); for (int m = 0; m < 3; m++) text(m == 0 ? 140 : m == 1 ? 185 : 224, y + 11.5f, 0, .95f, 0xffe98a, 1, RIGHT, sv.best[m][k] ? str(m == SOLO ? "%d%" : "%d", sv.best[m][k]) : "-"); }
}
static void setup(void)
{
    int d; backdrop(); if (header("SETTINGS")) { go(S_TITLE); return; }
    text(ui.w / 2, 60, 0, 1.1f, 0xc3bcf5, 1, MID, "MOVE BY");
    if (button(14, 72, ui.w / 2 - 20, 42, sv.tilt ? 0x5a5490 : 0x3fc463, A_HAND, 0, "DRAGGING")) { sv.tilt = 0; gm.dirty = 1; }
    if (button(ui.w / 2 + 6, 72, ui.w / 2 - 20, 42, sv.tilt ? 0x3fc463 : 0x5a5490, A_TILT, 0, "TILTING")) { sv.tilt = 1; gm.dirty = 1; }
    text_fit(ui.w / 2, 130, 0, .95f, ui.w - 24, 0xdcdcff, MID, sv.tilt ? "HOLD IT AS YOU LIKE, THEN TILT FROM THERE" : "PUT A FINGER ANYWHERE AND PULL");
    text(ui.w / 2, 164, 0, 1.1f, 0xc3bcf5, 1, MID, "YOUR NAME"); arrows(176, 36, &d); if (d) { sv.name = (sv.name + d + 8) & 7; gm.dirty = 1; }
    panel(44, 176, ui.w - 88, 36, 0x4b3cb0); text(ui.w / 2, 194, 1, 1, WHITE, 1, MID, PLAYER[sv.name & 7]);
    if (gm.reset == 0) { if (button(40, 330, ui.w - 80, 34, 0xd9475c, A_AGAIN, 0, "START OVER")) gm.reset = 1; }
    else { text(ui.w / 2, 286, 0, 1.1f, WHITE, 1, MID, "ERASE COINS, HOLES"); text(ui.w / 2, 300, 0, 1.1f, WHITE, 1, MID, "AND RECORDS?"); if (button(14, 330, ui.w / 2 - 20, 34, 0xd9475c, -1, 0, "ERASE")) { fresh(); gm.dirty = 1; gm.reset = 0; demo(); return; } if (button(ui.w / 2 + 6, 330, ui.w / 2 - 20, 34, 0x3fc463, -1, 0, "KEEP")) gm.reset = 0; }
}
static void paused(void)
{
    float y = ui.h / 2 - 96; fill(0, 0, ui.w, ui.h, 0x1a1050, 0x1a1050, .6f); layer();
    panel(28, y, ui.w - 56, 186, 0x4b3cb0); text(ui.w / 2, y + 22, 1, 1.2f, WHITE, 1, MID, "PAUSED");
    if (button(42, y + 44, ui.w - 84, 38, 0x3fc463, A_PLAY, 1, "RESUME")) { go(gm.prev == S_COUNT || g.t <= 0 ? S_COUNT : S_PLAY); return; }
    if (button(42, y + 92, ui.w - 84, 34, 0x2fa8ff, A_AGAIN, 1, "RESTART")) { begin(); return; }
    if (button(42, y + 136, ui.w - 84, 34, 0xff5d7a, A_HOME, 1, "QUIT")) { demo(); go(S_TITLE); }
}
static void result(void)
{
    float in = ease_back(minf(1, gm.st * 2.2f)), y = 40 + (1 - in) * 60, q = clampf((gm.st - .5f) / .9f, 0, 1); static const char *const P[8] = { "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH" }; int n = 0, win = gm.res_rank == 1;
    fill(0, 0, ui.w, ui.h, 0x1a1050, 0x1a1050, .55f);
    if (win) { pic(A_GLOW, ui.w / 2, y + 40, 260, 200, 0xffd23c, .5f); for (int k = 0; k < 26; k++) { float a = (float)k * 1.7f, px = (float)(k * 53 % 240) / 240 * ui.w + 8 * sine(gm.st * 2 + a), py = (float)((int)(gm.st * (50 + (float)(k * 17 % 40)) + (float)(k * 97 % 300)) % (int)(ui.h + 40)) - 20, s = 3.2f, c = cosine(gm.st * 5 + a), sn = sine(gm.st * 5 + a); r_quad_turn(px * ui.s, py * ui.s, c * s * ui.s, sn * s * ui.s, -sn * s * .65f * ui.s, c * s * .65f * ui.s, &ART[A_SOLID], hex(rainbow((float)(k % 6) / 6), 1)); } }
    layer();
    panel(18, y + 44, ui.w - 36, 246, 0x4b3cb0);
    if (sv.mode == SOLO) { text(ui.w / 2, y + 6, 1, 1.5f * in, WHITE, 1, MID, str("%d%", (int)((float)gm.res_pct * maxf(q, .01f)))); text(ui.w / 2, y + 30, 0, 1.1f, 0xcfd2ff, 1, MID, "OF THE CITY EATEN"); }
    else { text(ui.w / 2, y + 4, 1, 1.9f * in, win ? 0xffe14d : WHITE, 1, MID, win ? "YOU WIN!" : P[clampi(gm.res_rank - 1, 0, 7)]); text(ui.w / 2, y + 31, 0, 1.1f, 0xcfd2ff, 1, MID, MAP_NAME[sv.theme]); }
    for (int k = 0; k < 3; k++) { float s = k < gm.res_stars ? ease_back(clampf((gm.st - .5f - (float)k * .22f) * 4, 0, 1)) : 0; pic(A_STARO, ui.w / 2 + (float)(k - 1) * 42, y + 68 - (k == 1 ? 4 : 0), 36, 36, WHITE, 1); if (s > .05f) pic(A_STAR, ui.w / 2 + (float)(k - 1) * 42, y + 68 - (k == 1 ? 4 : 0), 38 * s, 38 * s, WHITE, 1); }
    text(32, y + 100, 0, 1.05f, 0xcfd2ff, 1, LEFT, "SCORE"); text(ui.w - 32, y + 100, 1, .95f, WHITE, 1, RIGHT, str("%d", (int)(ho[0].score * q))); if (gm.res_best) text(110, y + 100.5f, 0, .75f, 0xffe14d, .7f + .3f * sine(gm.st * 7), MID, "NEW BEST!");
    text(32, y + 121, 0, 1.1f, 0xcfd2ff, 1, LEFT, "THINGS EATEN"); text(ui.w - 32, y + 121, 0, 1.2f, WHITE, 1, RIGHT, str("%d", (int)((float)ho[0].eaten * q)));
    text(32, y + 140, 0, 1.1f, 0xcfd2ff, 1, LEFT, "HOLES SWALLOWED"); text(ui.w - 32, y + 140, 0, 1.2f, WHITE, 1, RIGHT, str("%d", ho[0].kills));
    pic(A_COIN, 41, y + 163, 20, 20, WHITE, 1); text(54, y + 163, 1, .9f, 0xffe98a, 1, LEFT, str("+%d", (int)((float)gm.res_coins * q)));
    { int l = player_level(), a = l > 1 ? xp_for(l - 1) : 0; pic(A_STAR, 129, y + 163, 22, 22, WHITE, 1); text(142, y + 157, 0, .9f, WHITE, 1, LEFT, str("LEVEL %d", l)); bar(142, y + 163, 67, 9, (float)(sv.xp - a) / (float)(xp_for(l) - a) * q, 0x57d08a); }
    for (int i = 0; i < 3; i++) n += sv.goal[i].done;
    if (gm.res_level) { int m = -1; for (int k = 1; k < 4; k++) if (MAP_LEVEL[k] == gm.res_level) m = k; text(ui.w / 2, y + 186, 0, 1.1f, 0xa8f27a, 1, MID, m > 0 ? MAP_NAME[m] : "LEVEL UP!"); if (m > 0) text(ui.w / 2, y + 199, 0, .9f, 0xa8f27a, 1, MID, "UNLOCKED!"); }
    else if (n) text_fit(ui.w / 2, y + 190, 0, 1.05f, ui.w - 56, 0xffc27a, MID, "GOAL REACHED! CLAIM IT AT HOME");
    if (gm.st > .6f) {
        if (button(30, y + 210, ui.w - 60, 38, 0x3fc463, A_AGAIN, 1, "AGAIN")) { begin(); return; }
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
            g.left -= (float)steps * STEP;
            if (g.left <= 0 || (sv.mode == BATTLE && (g.alive <= 1 || !ho[0].alive)) || (sv.mode == SOLO && g.gone >= g.total)) { g.left = maxf(0, g.left); finish(); }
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
    case S_COUNT: { int n = 3 - (int)(gm.st / .9f); float q = gm.st / .9f - (float)(int)(gm.st / .9f); hud(); layer(); text(ui.w / 2, ui.h * .36f, 1, 3.4f * (.7f + .3f * ease_back(minf(1, q * 3))), 0xffe14d, minf(1, (1 - q) * 4), MID, str("%d", maxi(1, n))); break; }
    case S_PLAY: hud(); if (g.t < .7f) { layer(); text(ui.w / 2, ui.h * .36f, 1, 2.6f + g.t, 0x8bf27a, 1 - g.t / .7f, MID, "GO!"); } break;
    case S_PAUSE: hud(); layer(); paused(); break;
    case S_OVER: hud(); layer(); { float q = ease_back(minf(1, gm.st * 2.5f)); fill(0, ui.h * .38f - 34 * q, ui.w, 68 * q, 0x2a1b78, 0x2a1b78, .7f); text(ui.w / 2, ui.h * .38f, 1, 1.7f * q, 0xffe14d, 1, MID, sv.mode == BATTLE && !ho[0].alive ? "SWALLOWED!" : g.left > 0 ? "WINNER!" : "TIME'S UP!"); } break;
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
