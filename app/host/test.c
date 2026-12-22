/* test.c <part> [seed]: checks every frame against the limits of the iPod's driver while
 * bots play, fingers tap at random, saves are damaged and the screen changes shape. */
#include "../core/gulp.c"
#include "soft.h"
static int fails, checks; static uint32_t tr = 1;
static uint32_t R(void) { tr ^= tr << 13; tr ^= tr >> 17; tr ^= tr << 5; return tr; }
#define OK(c, ...) do { checks++; if (!(c)) { if (fails++ < 8) { printf("  FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static int W = 240, H = 432, LIM = 1250, maxt, maxd, lostf, frames; static uint32_t ms;
static void sane(void)
{
    int linked = 0, live = 0, alive = 0;
    for (int c = 0; c < CELLS * CELLS; c++) for (int i = head[c]; i >= 0; i = ob[i].next) { linked++; OK(ob[i].cell == c && linked <= n_ob, "list of cell %d broken", c); if (linked > n_ob) return; }
    for (int i = 0; i < n_ob; i++) { const obj_t *o = &ob[i]; live += o->state != GONE; OK(o->x == o->x && o->y == o->y && o->z == o->z && o->tilt == o->tilt && fabs_(o->x) < 1000 && fabs_(o->z) < 1000 && o->y > -200 && o->y < 5, "thing %d (%s, state %d, tilt %g, vy %g, city %d) at %g %g %g", i, THING[o->model], o->state, o->tilt, o->vy, g.theme, o->x, o->y, o->z); }
    { int n = 0; for (int i = 0; i < n_ob; i++) n += ob[i].state == LOOSE; OK(n == g.n_loose, "%d loose, counted %d", n, g.n_loose); }
    OK(live == linked, "%d live, %d linked", live, linked);
    for (int i = 0; i < n_ho; i++) { const hole_t *h = &ho[i]; alive += h->alive; OK(h->x >= 0 && h->x <= MAP && h->z >= 0 && h->z <= MAP && h->r >= 0 && h->r < 17 && h->score >= 0, "hole %d: %g %g r %g", i, h->x, h->z, h->r); OK(h->rank >= 1 && h->rank <= NHOLES, "rank"); }
    OK(alive == g.alive, "alive %d, counted %d", alive, g.alive);
}
static int hold; static float grip[3];
/* Hold it with the top edge raised by `up` degrees and the right edge lowered by `right`, with a trembling hand. */
static void pose(float up, float right)
{
    float u = up * 3.14159265f / 180, r = right * 3.14159265f / 180, v[3] = { sinf(r), sinf(u) * cosf(r), cosf(u) * cosf(r) };
    hold = 1; for (int k = 0; k < 3; k++) grip[k] = v[k] + (float)((int)(R() % 41) - 20) * .001f;
}
static const gc_list *F1(int down, int x, int y, int step)
{
    gc_input in = { .w = W, .h = H, .ms = ms += (uint32_t)step, .down = down, .x = x, .y = y, .has_tilt = 1, .tilt_x = (float)((int)(R() % 2000) - 1000) * .001f, .tilt_y = .3f, .tilt_z = .8f }; if (hold) { in.tilt_x = grip[0]; in.tilt_y = grip[1]; in.tilt_z = grip[2]; } int n;
    const gc_list *l = gc_frame(&in); const char *e = check(l, W, H, LIM); OK(!e, "screen %d %dx%d: %s", gm.screen, W, H, e ? e : ""); OK(l->nd <= (LIM > 2000 ? 250 : 30), "%d draws", l->nd);
    if (r_tris > maxt) maxt = r_tris; if (r_nd > maxd) maxd = r_nd; if (LIM == 1250) OK(!gm.ui_lost, "screen %d: %d triangles of the interface left out", gm.screen, gm.ui_lost); if (r_lost) lostf++; frames++; if (frames % 97 == 0) sane(); gc_save(&n); return l;
}
static void drive(void)
{
    static float x, z; hole_t k = ho[0];
    if (gm.screen != S_PLAY || !ho[0].alive) { F1(0, 0, 0, 16); return; }
    ho[0].dx = x; ho[0].dz = z; ho[0].skill = .9f; steer(0); x = ho[0].dx; z = ho[0].dz; ho[0].dx = k.dx; ho[0].dz = k.dz;
    if (!gm.joy) F1(1, W / 2, H * 3 / 4, 16 + (int)(R() % 18)); else F1(1, (int)((gm.jx + x * 24) * ui.s), (int)((gm.jy + z * 24) * ui.s), 16 + (int)(R() % 18));
}
static void tap(float x, float y) { F1(0, 0, 0, 16); F1(1, (int)(x * ui.s), (int)(y * ui.s), 16); F1(0, 0, 0, 16); }
int main(int c, char **v)
{
    int part = atoi(v[1]); gc_config cf = { .max_tris = 1250, .seed = c > 2 ? (uint32_t)atoi(v[2]) : 9 }; tr = cf.seed * 77773 + 1; static const char *const N[] = { "", "bots play whole rounds", "random fingers", "saves", "screen shapes", "every screen by hand", "tilting", "falling and rolling", "modes and settings" };
    if (part != 4) gc_init(&cf, 0, 0);
    if (part == 1) for (int r = 0; r < 12; r++) {
        sv.mode = r % N_MODES; sv.theme = (r * 3 + (int)cf.seed * 2) % N_CITIES; sv.skin = (r + (int)cf.seed * 5) % N_SKINS; sv.opt[O_ZOOM] = (uint8_t)(r % 3); sv.opt[O_RIVALS] = (uint8_t)(r / 3 % 3); sv.seen = r > 0; sv.tilt = 0; int games = sv.games; begin();
        for (int i = 0; i < 20000 && gm.screen != S_RESULT; i++) { drive(); if (r % 4 == 1 && i == 900) give(0, 1200); if (r % 5 == 2 && i == 600) give(1, 2500); if (sv.mode == ZEN && i == 6000 && gm.screen == S_PLAY) finish(); OK(g.n_loose >= 0 && g.n_loose <= MAXLOOSE, "%d bodies loose", g.n_loose); }
        OK(gm.screen == S_RESULT, "round %d never ended", r); OK(sv.games == games + 1, "round not counted"); OK(gm.res_rank >= 1 && gm.res_rank <= 8, "rank %d", gm.res_rank); OK(gm.res_pct <= 100 && g.gone <= g.total + 1, "ate %g of %g", g.gone, g.total);
        for (int i = 0; i < 200; i++) F1(0, 0, 0, 16);
        OK(maxi(n_ob, 0) < MAXOBJ, "city full"); OK(n_mo >= 60, "only %d on the move", n_mo);
    }
    if (part == 2) for (int i = 0; i < 60000; i++) {
        static int d, x, y; if (R() % 6 == 0) { d = !d; x = (int)(R() % 260) - 10; y = (int)(R() % 450) - 10; } if (R() % 3000 == 0) ms += R(); if (R() % 5000 == 0) gc_pause(); if (R() % 4000 == 0) { sv.xp += 300; sv.coins += 400; } if (R() % 900 == 0 && g.playing && gm.screen == S_PLAY) { give((int)(R() % (uint32_t)n_ho), (float)(R() % 900)); if (R() % 4 == 0) g.left = 1; }
        F1(d, x + (int)(R() % 9), y + (int)(R() % 9), 1 + (int)(R() % 60)); OK(sv.coins >= 0 && sv.skin < N_SKINS && (sv.owned >> sv.skin & 1) && sv.theme < N_CITIES && sv.mode < N_MODES, "state"); if (gm.screen == S_PLAY) OK(player_level() >= MAP_LEVEL[sv.theme], "played a locked city");
    }
    if (part == 3) {
        static uint8_t b[sizeof(save_t) + 8], a[sizeof(save_t)]; int n = 0; const void *p; F1(0, 0, 0, 16); sv.coins = 777; sv.xp = 900; sv.owned = 0x8001; sv.skin = 15; gm.dirty = 1; p = gc_save(&n); OK(p && n == (int)sizeof a && n <= 512, "size %d", n); memcpy(a, p, sizeof a); OK(!gc_save(&n), "saved twice");
        n = sizeof a; { uint32_t s1 = gc_save_stamp(a, n), s2; OK(s1 > 0, "stamp"); gm.dirty = 1; p = gc_save(&n); s2 = gc_save_stamp(p, n); OK(s2 > s1, "stamp grows"); }
        gc_init(&cf, a, n); OK(sv.coins == 777 && sv.skin == 15 && sv.xp == 900, "comes back"); F1(0, 0, 0, 16);
        for (int i = 0; i < 4000; i++) { memcpy(b, a, sizeof a); int len = n; if (i & 1) b[R() % sizeof a] ^= (uint8_t)(1 + R() % 255); else if (i & 2) len = (int)(R() % (sizeof a + 8)); else for (unsigned k = 0; k < sizeof a; k++) b[k] = (uint8_t)R(); if (len == n && !memcmp(a, b, sizeof a)) continue; OK(!gc_save_stamp(b, len), "took a bad save"); }
        gc_init(&cf, b, n); OK(sv.coins == 40 && sv.owned == 1 && sv.goal[0].want > 0, "fresh start");
        for (int i = 0; i < 300; i++) { save_t t; for (unsigned k = 0; k < sizeof t; k++) ((uint8_t *)&t)[k] = (uint8_t)R(); t.magic = SAVE_MAGIC; t.version = 2; t.size = sizeof t; t.sum = sum_of(&t, SUM_LEN); gc_init(&cf, &t, sizeof t); for (int s = 0; s < 6; s++) { go((int[]){ S_TITLE, S_SKINS, S_GOALS, S_STATS, S_SETUP, S_TITLE }[s]); F1(0, 0, 0, 16); } }
        {   /* what 1.1 left behind: everything earned comes along */
            save1_t o = { .magic = SAVE_MAGIC, .stamp = 41, .size = sizeof o, .version = 1, .owned = 0x8007, .coins = 1234, .xp = 567, .best = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 }, { 9, 10, 11, 12 } }, .games = 30, .wins = 12, .eaten = 4000, .kills = 77, .top_score = 2222, .skin = 15, .mode = SOLO, .theme = 1, .tilt = 1, .name = 3, .seen = 1, .goal_n = 9, .stars = { 3, 2, 1, 0 }, .goal = { { 0, 1, 0, 0, 5, 60 }, { 5, 0, 1, 0, 500, 500 }, { 9, 0, 0, 0, 1, 2 } } }; uint8_t *raw = (uint8_t *)&o;
            OK(sizeof o == 164, "the old save is %d bytes", (int)sizeof o); o.sum = sum_of(&o, (int)sizeof o - 4); OK(gc_save_stamp(&o, sizeof o) == 41, "old stamp"); gc_init(&cf, &o, sizeof o);
            OK(sv.coins == 1234 && sv.xp == 567 && sv.owned == 0x8007 && sv.skin == 15 && sv.mode == SOLO && sv.theme == 1 && sv.tilt == 1 && sv.name == 3 && sv.games == 30 && sv.wins == 12 && sv.top_score == 2222 && sv.kills == 77 && sv.eaten == 4000, "old save: totals");
            OK(sv.best[0][3] == 4 && sv.best[1][0] == 5 && sv.best[2][2] == 11 && sv.best[RUSH][0] == 0 && sv.stars[SOLO][0] == 3 && sv.stars[SOLO][2] == 1 && sv.goal[1].done && sv.goal[2].want == 2 && sv.opt[O_DRAG] == 2 && sv.opt[O_NAMES] == 1, "old save: records");
            gm.dirty = 1; p = gc_save(&n); OK(n == (int)sizeof(save_t) && gc_save_stamp(p, n) == 42, "written as the new kind"); raw[30] ^= 1; OK(!gc_save_stamp(&o, sizeof o), "a damaged old save is refused");
        }
        for (int i = 0; i < 400; i++) { for (int k = 0; k < 3; k++) new_goal(k); OK(sv.goal[0].kind != sv.goal[1].kind && sv.goal[1].kind != sv.goal[2].kind && sv.goal[0].kind != sv.goal[2].kind, "goals repeat"); sv.xp = (int)(R() % 9000); }
    }
    if (part == 4) { static const int S[][3] = { { 240, 432, 1250 }, { 320, 480, 1250 }, { 640, 1136, 1250 }, { 1179, 2556, 1250 }, { 1536, 2048, 1250 }, { 2556, 1179, 1250 }, { 240, 432, 300 }, { 100, 180, 1250 }, { 432, 240, 1250 } };
        for (int k = 0; k < 9; k++) { W = S[k][0]; H = S[k][1]; LIM = cf.max_tris = S[k][2]; gc_init(&cf, 0, 0); for (int i = 0; i < 40; i++) F1(0, 0, 0, 16); sv.theme = k % N_CITIES; sv.mode = k % N_MODES; begin(); for (int i = 0; i < 900; i++) { drive(); if (i == 400) give(0, 400); if (i == 600) give(0, 2000); } finish(); for (int i = 0; i < 250; i++) F1(0, 0, 0, 16); for (int s = S_SKINS; s <= S_SETUP + 2; s++) { gm.tab = maxi(0, s - S_SETUP); gm.page = s & 1; gm.record = k % N_MODES; go(mini(s, S_SETUP)); for (int i = 0; i < 5; i++) F1(0, 0, 0, 16); } } }
    if (part == 5) {        /* press the buttons a player would, and see that each does its job */
        float y0; for (int i = 0; i < 90; i++) F1(0, 0, 0, 16); y0 = ui.h - 226;
        OK(!gm.ui_lost, "title is missing %d triangles", r_lost);
        tap(ui.w - 25, y0 + 19); OK(sv.mode == 1, "mode arrow"); tap(25, y0 + 19); OK(sv.mode == 0, "mode arrow back"); tap(ui.w - 25, y0 + 67); OK(sv.theme == 1, "city arrow"); tap(120, y0 + 121); OK(gm.screen == S_TITLE, "a locked city must not start"); tap(25, y0 + 67); OK(sv.theme == 0, "city arrow back");
        tap(36, y0 + 180); OK(gm.screen == S_SKINS, "holes"); tap(90, 80); OK(!(sv.owned & 2) && sv.coins == 40, "cannot afford"); sv.coins = 100; tap(90, 80); OK((sv.owned & 2) && sv.skin == 1 && sv.coins == 40, "buys"); tap(30, 80); OK(sv.skin == 0, "wears"); tap(24, 23); OK(gm.screen == S_TITLE, "back");
        tap(92, y0 + 180); OK(gm.screen == S_GOALS, "goals"); sv.goal[0].done = 1; sv.goal[0].have = sv.goal[0].want; { int k = sv.goal_n, m = sv.coins; F1(0, 0, 0, 16); tap(120, 56 + 69); OK(sv.goal_n == k + 1 && sv.coins > m && !sv.goal[0].done, "claims"); } tap(24, 23);
        tap(148, y0 + 180); OK(gm.screen == S_STATS, "records"); tap(24, 23); tap(204, y0 + 180); OK(gm.screen == S_SETUP, "settings"); tap(180, 108); OK(sv.tilt == 1, "tilting"); tap(60, 108); OK(sv.tilt == 0, "dragging"); tap(ui.w - 26, 170); OK(sv.opt[O_DRAG] == 3, "drag sensitivity up"); tap(ui.w - 105, 170); tap(ui.w - 105, 170); OK(sv.opt[O_DRAG] == 1, "and down"); for (int i = 0; i < 6; i++) tap(ui.w - 26, 206); OK(sv.opt[O_TILT] == 4, "tilt sensitivity stops at the top"); tap(ui.w - 26, 242); OK(sv.opt[O_FLIP] == 1, "flips"); tap(ui.w - 26, 278); OK(sv.opt[O_STICK] == 0, "stick");
        tap(120, 61); OK(gm.tab == 1, "game tab"); tap(ui.w - 26, 102); OK(sv.opt[O_ZOOM] == 2, "camera"); tap(ui.w - 26, 138); OK(sv.opt[O_RIVALS] == 2, "rivals"); tap(ui.w - 26, 174); OK(sv.opt[O_POWERS] == 0, "power-ups"); tap(ui.w - 26, 210); OK(sv.opt[O_SHAKE] == 0, "shake"); tap(ui.w - 26, 246); OK(sv.opt[O_NAMES] == 0, "names"); tap(120, 347); { int same = 1; for (int k = 0; k < N_OPTS; k++) same &= sv.opt[k] == OPT_0[k]; OK(same, "usual settings"); }
        tap(200, 61); OK(gm.tab == 2, "player tab"); tap(ui.w - 25, 130); OK(sv.name == 1, "name"); tap(120, 347); OK(gm.reset == 1, "asks first"); tap(180, 347); OK(sv.name == 1 && !gm.reset, "keeps"); tap(120, 347); tap(60, 347); OK(sv.name == 0 && gm.screen == S_SETUP, "erases"); tap(24, 23);
        tap(120, y0 + 121); OK(gm.screen == S_COUNT, "play"); for (int i = 0; i < 190; i++) F1(0, 0, 0, 16); OK(gm.screen == S_PLAY, "count"); { float x = ho[0].x; for (int i = 0; i < 40; i++) F1(1, 100 + mini(i * 3, 60), 300, 16); OK(ho[0].x > x + 1, "drag right moves right"); x = ho[0].z; for (int i = 0; i < 40; i++) F1(1, 160, 300 - mini(i * 3, 80), 16); OK(ho[0].z < x - 1, "drag up moves up"); F1(0, 0, 0, 16); for (int i = 0; i < 40; i++) F1(0, 0, 0, 16); x = ho[0].x; for (int i = 0; i < 20; i++) F1(0, 0, 0, 16); OK(fabs_(ho[0].x - x) < .05f, "stops on lifting"); }
        tap(ui.w - 18, 17); OK(gm.screen == S_PAUSE, "pause"); { float t = g.left; for (int i = 0; i < 60; i++) F1(0, 0, 0, 16); OK(g.left == t, "time stands still"); } tap(120, ui.h / 2 - 8); OK(gm.screen == S_SETUP && gm.paused, "settings from the pause"); { float t = g.left; tap(ui.w - 26, 170); OK(sv.opt[O_DRAG] == 3 && g.left == t, "changed mid-round"); } tap(200, 61); tap(120, 347); OK(!gm.reset, "no starting over mid-round"); tap(24, 23); OK(gm.screen == S_PAUSE, "back to the pause"); tap(120, ui.h / 2 - 53); OK(gm.screen == S_PLAY, "resume"); ms += 5000; F1(0, 0, 0, 16); OK(gm.screen == S_PAUSE, "pauses when called away"); tap(120, ui.h / 2 + 76); OK(gm.screen == S_TITLE, "quit"); tap(36, y0 + 180); tap(120, ui.h - 43); OK(gm.page == 1, "more holes"); sv.coins = 5000; tap(90, 80); OK(sv.skin == 17 && (sv.owned >> 17 & 1), "buys from the second page"); tap(24, 23); tap(148, y0 + 180); { int m = gm.record; tap(ui.w - 25, 50 + 5 * 27 + 34 + 16); OK(gm.record == (m + 1) % N_MODES, "records by mode"); } tap(24, 23);
        for (int m = 0; m < N_CITIES; m++) { sv.xp = 5000; sv.theme = m; begin(); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); sv.tilt = m & 1; for (int i = 0; i < 30; i++) F1(0, 0, 0, 16); sv.tilt = 0; g.left = .1f; for (int i = 0; i < 260; i++) F1(0, 0, 0, 16); OK(gm.screen == S_RESULT, "result"); OK(!gm.ui_lost, "result is missing %d", r_lost); tap(120, m & 1 ? 40 + 229 : 40 + 269); OK(gm.screen == (m & 1 ? S_COUNT : S_TITLE), "leaves the result"); }
    }
    if (part == 6) {        /* flat on a table, in the hand, upright, and lying down looking up at it */
        static const float UP[] = { 0, 20, 45, 70, 90, 120, 150 }; sv.xp = 5000; sv.seen = 1;
        for (int k = 0; k < 7; k++) for (int way = 0; way < 5; way++) {
            static const int D[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; float x = 0, z = 0, far = 0;        /* up, right */
            sv.tilt = 1; sv.mode = SOLO; begin(); while (gm.screen == S_COUNT) { pose(UP[k], 0); F1(0, 0, 0, 16); }
            for (int i = 0; i < 90; i++) { pose(UP[k] + 12.f * (float)D[way][0], 12.f * (float)D[way][1]); F1(0, 0, 0, 16); if (i > 40) { x += ho[0].dx / 49; z += ho[0].dz / 49; far = maxf(far, root(ho[0].dx * ho[0].dx + ho[0].dz * ho[0].dz)); } }
            OK(far <= 1.001f, "faster than a finger: %g", far);
            if (!way) OK(far == 0, "held still at %g but moves %g", UP[k], far);
            if (D[way][0]) OK(z * (float)D[way][0] > .6f && fabs_(x) < .2f, "top edge %s at %g: moves %g, %g", D[way][0] > 0 ? "raised (towards the player)" : "lowered", UP[k], x, z);
            if (D[way][1]) OK(x * (float)D[way][1] > .6f && fabs_(z) < .2f, "leaning %s at %g: moves %g, %g", D[way][1] > 0 ? "right" : "left", UP[k], x, z);
            for (int i = 0; i < 40; i++) { pose(UP[k], 0); F1(0, 0, 0, 16); } OK(ho[0].dx == 0 && ho[0].dz == 0, "does not stop when level again");
        }
        for (int i = 0; i < 300; i++) { pose(150, 0); if (i % 10 < 2) grip[0] = grip[1] = 4; F1(0, 0, 0, 16); OK(ho[0].dx == 0 && ho[0].dz == 0, "a knock moves it"); }
        hold = 0;
    }
    if (part == 7) for (int th = 0; th < 2; th++) {     /* knocks, on the ground and on the moon */
        #define ALONE(m_) (start_round(ZEN, th ? MOON : DOWNTOWN, 0, "", 1, 9, 0), g.powers = 0, n_ob = n_mo = 0, memset(head, -1, sizeof head), ho[0].x = ho[0].z = 20, put(m_, 120, 120, 0, 0xffffff))
        for (int m = 0; m < N_MODELS - 1; m++) for (int k = 0; k < 4; k++) {
            static const float HIT[4] = { .4f, 1.4f, 3, 8 }; int i = ALONE(m), still = 0; float top = 0; obj_t *o = &ob[i];
            jolt(116, 118, 12, HIT[k], -1);
            for (int s = 0; s < 1200; s++) { step_world(); top = maxf(top, o->y); OK(o->x == o->x && o->tilt == o->tilt && o->y > -MODEL[m].h - 1, "%s loses itself: %g %g", THING[m], o->tilt, o->y); still = o->state == STILL ? still + 1 : 0; }
            OK(still > 30 || (m == M_TUMBLE), "%s never comes to rest after %g: state %d tilt %g v %g %g", THING[m], HIT[k], o->state, o->tilt, o->tv, o->vx);
            if (o->state == STILL && !rolls(m)) { float q = o->tilt / (PI / 2), e = q - (float)(int)(q + (q < 0 ? -.5f : .5f)); OK(fabs_(e) < .03f, "%s rests at an angle: %g", THING[m], o->tilt); OK(fabs_(o->y - (o->free ? rest_y(o) : 0)) < .02f, "%s rests off the ground: %g", THING[m], o->y); }
            if (MODEL[m].need > 3) OK(o->tilt == 0 && o->x == 120, "%s is too heavy to move", THING[m]);
        }
        { int i = ALONE(M_LAMP); ob[i].state = LEAN; ob[i].tv = .3f; for (int s = 0; s < 900; s++) step_world(); OK(ob[i].tilt == 0 && ob[i].state == STILL, "a nudged lamp stands up again"); ob[i].state = LEAN; ob[i].tv = 2.6f; for (int s = 0; s < 900; s++) step_world(); OK(fabs_(ob[i].tilt - PI / 2) < .01f, "a shoved lamp falls over: %g", ob[i].tilt); }
        { int i = ALONE(M_BALL); float hop = 0; set_loose(i, 6, 5, 0); for (int s = 0; s < 1500; s++) { step_world(); hop = maxf(hop, ob[i].y); } OK(ob[i].x > 124 && ob[i].state == STILL, "a kicked ball rolls and stops"); OK(th ? hop > 1 : hop < .9f, "hops %g", hop); }
        for (int m = 0; m < N_MODELS - 1; m++) for (int k = 0; k < 2; k++) {        /* a hole big enough takes it, standing or knocked over; a smaller one never does */
            int i = ALONE(m), in = -1; float r = MODEL[m].need; if (k) { set_loose(i, 0, 3, 0); ob[i].tilt = PI / 2; ob[i].y = maxf(ob[i].y, rest_y(&ob[i])); }
            ho[0].x = 120 - r - 6; ho[0].z = 120; for (int s = 0; s < 900 && in < 0; s++) { int l = LEVELS - 1; while (l && LEVEL_R[l] > r * 1.08f + .2f) l--; ho[0].level = l; ho[0].score = (float)LEVEL_P[l]; ho[0].r = r * 1.02f + .02f; ho[0].dx = clampf((ob[i].x - ho[0].x) * .3f, -1, 1); ho[0].dz = clampf((ob[i].z - ho[0].z) * .3f, -1, 1); step_world(); if (ob[i].touched == 2) in = s; }
            OK(in >= 0, "%s (%s) is not swallowed at its size: state %d tilt %g", THING[m], k ? "lying" : "standing", ob[i].state, ob[i].tilt);
        }
        { int i = ALONE(M_STATUE); for (int s = 0; s < 600; s++) { ho[0].x = 119; ho[0].z = 120; ho[0].r = 1.2f; step_world(); } OK(ob[i].state != FALL && ob[i].state != GONE, "too big, but swallowed"); }
    }
    if (part == 8) {
        sv.xp = 9000; sv.seen = 1;
        for (int m = 0; m < N_MODES; m++) { int coins = sv.coins; float left; sv.mode = m; sv.theme = m % N_CITIES; begin(); OK(n_ho == (m >= SOLO ? 1 : NHOLES), "rivals"); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); left = g.left; for (int i = 0; i < 60; i++) F1(0, 0, 0, 16); OK(m == ZEN ? g.left > left : g.left < left, "the clock runs"); 
            if (m == ZEN) { gc_pause(); F1(0, 0, 0, 16); g.t = 9; tap(120, ui.h / 2 + 76); } else { g.left = .05f; } for (int i = 0; i < 260; i++) F1(0, 0, 0, 16); OK(gm.screen == S_RESULT && sv.coins >= coins, "%s ends", MODE_NAME[m]); go(S_TITLE); }
        /* eating wins time, and a finished wish brings another */
        sv.mode = RUSH; begin(); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); { float t = g.left; for (int i = 0; i < 12; i++) { int k = put(M_CONE, ho[0].x + .1f, ho[0].z + .1f, 0, 0); (void)k; for (int s = 0; s < 40; s++) F1(0, 0, 0, 16); } OK(ho[0].eaten >= 12 && g.left > t - 7.2f, "rush: eaten %d, %g to %g", ho[0].eaten, t, g.left); }
        sv.mode = HUNT; for (int r = 0; r < 14; r++) { sv.theme = r % N_CITIES; begin(); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); OK(g.want >= 0 && g.want_n > 0 && nearest_want() >= 0, "a wish that exists"); for (int q = 0; q < 14; q++) { int was = g.lists; float t = g.left; give(0, 60 * (float)(q + 1)); for (int s = 0; s < 40; s++) F1(0, 0, 0, 16);
            for (int n2 = 0; n2 < 12 && g.lists == was; n2++) { ho[0].r = maxf(ho[0].r, MODEL[g.want].need * 1.05f); { int k = put(g.want, ho[0].x, ho[0].z, 0, 0); (void)k; } for (int s = 0; s < 60 && g.lists == was; s++) { F1(0, 0, 0, 16); ho[0].r = maxf(ho[0].r, MODEL[g.want].need * 1.05f); } } OK(g.lists == was + 1, "wish %d for %s not granted", q, THING[g.want]); OK(g.left > t - 14, "time"); g.left = maxf(g.left, 30); } OK(MODEL[g.want].need <= ho[0].r * 1.1f, "asks for something too big"); }
        /* each power-up does what it says */
        for (int k = 0; k < N_POWERS; k++) { sv.mode = CLASSIC; sv.theme = 0; begin(); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); pu[0] = (power_t){ ho[0].x, ho[0].z, 0, k }; F1(0, 0, 0, 16); F1(0, 0, 0, 16); OK(ho[0].power == k && g.grabbed == 1 && pu[0].wait > 0, "grabbed %s", POWER_NAME[k]);
            if (k == TURBO) { ho[0].power_t = 8; OK(speed_of(&ho[0]) > (6.4f + ho[0].r * .95f) * 1.4f, "faster"); }
            if (k == GIANT) { for (int i = 0; i < 90; i++) F1(0, 0, 0, 16); OK(ho[0].r > LEVEL_R[ho[0].level] * 1.25f, "bigger"); }
            if (k == FREEZE) { float x[NHOLES]; for (int i = 0; i < 60; i++) F1(0, 0, 0, 16); for (int i = 1; i < NHOLES; i++) x[i] = ho[i].x + ho[i].z; for (int i = 0; i < 60; i++) F1(0, 0, 0, 16); for (int i = 1; i < NHOLES; i++) if (ho[i].alive) OK(fabs_(ho[i].x + ho[i].z - x[i]) < .2f, "rival %d still moves", i); }
            if (k == MAGNET) { int i = put(M_CONE, ho[0].x + 5, ho[0].z, 0, 0); for (int s = 0; s < 240; s++) F1(0, 0, 0, 16); OK(ob[i].state == GONE || ob[i].state == FALL, "the magnet leaves it: %g away", ob[i].x - ho[0].x); }
            for (int i = 0; i < 600; i++) F1(0, 0, 0, 16); OK(ho[0].power != k || g.grabbed > 1, "wears off"); }
        sv.opt[O_POWERS] = 0; begin(); for (int i = 0; i < 1500; i++) drive(); OK(g.grabbed == 0, "power-ups stay off"); sv.opt[O_POWERS] = 1;
        /* sensitivity: the same small push, faster at every step up */
        for (int t = 0; t < 2; t++) { float was = 0; for (int k = 0; k < 5; k++) { float v; sv.mode = SOLO; sv.tilt = t; sv.opt[O_DRAG] = sv.opt[O_TILT] = (uint8_t)k; hold = 0; begin(); while (gm.screen == S_COUNT) { pose(30, 0); F1(0, 0, 0, 16); }
            for (int i = 0; i < 60; i++) { pose(30, t ? 6 : 0); if (t) F1(0, 0, 0, 16); else F1(1, i ? 127 : 120, 300, 16); } v = ho[0].dx; OK(v > was + .02f && v <= 1.001f, "%s at %d: %g after %g", t ? "tilt" : "drag", k, v, was); was = v; } }
        sv.tilt = 1; sv.opt[O_TILT] = 2; for (int k = 0; k < 2; k++) { sv.opt[O_FLIP] = (uint8_t)k; begin(); while (gm.screen == S_COUNT) { pose(30, 0); F1(0, 0, 0, 16); } for (int i = 0; i < 60; i++) { pose(42, 0); F1(0, 0, 0, 16); } OK(k ? ho[0].dz < -.5f : ho[0].dz > .5f, "flipped %d: %g", k, ho[0].dz); } hold = 0;
    }
    printf("%-26s seed %u: %d checks, %d failed; %d frames, most %d triangles, %d draws; %d frames left something out\n", N[part], cf.seed, checks, fails, frames, maxt, maxd, lostf); return fails != 0;
}
