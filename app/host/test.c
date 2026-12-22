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
    for (int i = 0; i < n_ob; i++) { const obj_t *o = &ob[i]; live += o->state != GONE; OK(o->x == o->x && o->y == o->y && o->z == o->z && o->tilt == o->tilt && fabs_(o->x) < 1000 && fabs_(o->z) < 1000 && o->y > -200 && o->y < 5, "thing %d at %g %g %g", i, o->x, o->y, o->z); }
    OK(live == linked, "%d live, %d linked", live, linked);
    for (int i = 0; i < n_ho; i++) { const hole_t *h = &ho[i]; alive += h->alive; OK(h->x >= 0 && h->x <= MAP && h->z >= 0 && h->z <= MAP && h->r >= 0 && h->r < 16 && h->score >= 0, "hole %d: %g %g r %g", i, h->x, h->z, h->r); OK(h->rank >= 1 && h->rank <= NHOLES, "rank"); }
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
    int part = atoi(v[1]); gc_config cf = { .max_tris = 1250, .seed = c > 2 ? (uint32_t)atoi(v[2]) : 9 }; tr = cf.seed * 77773 + 1; static const char *const N[] = { "", "bots play whole rounds", "random fingers", "saves", "screen shapes", "every screen by hand", "tilting" };
    if (part != 4) gc_init(&cf, 0, 0);
    if (part == 1) for (int r = 0; r < 12; r++) {
        sv.mode = r % 3; sv.theme = (r / 3 + (int)cf.seed) & 3; sv.skin = (r + (int)cf.seed * 5) & 15; sv.seen = r > 0; sv.tilt = 0; int games = sv.games; begin();
        for (int i = 0; i < 20000 && gm.screen != S_RESULT; i++) { drive(); if (r % 4 == 1 && i == 900) give(0, 1200); if (r % 5 == 2 && i == 600) give(1, 2500); }
        OK(gm.screen == S_RESULT, "round %d never ended", r); OK(sv.games == games + 1, "round not counted"); OK(gm.res_rank >= 1 && gm.res_rank <= 8, "rank %d", gm.res_rank); OK(gm.res_pct <= 100 && g.gone <= g.total + 1, "ate %g of %g", g.gone, g.total);
        for (int i = 0; i < 200; i++) F1(0, 0, 0, 16);
        OK(maxi(n_ob, 0) < MAXOBJ, "city full"); OK(n_mo >= 60, "only %d on the move", n_mo);
    }
    if (part == 2) for (int i = 0; i < 60000; i++) {
        static int d, x, y; if (R() % 6 == 0) { d = !d; x = (int)(R() % 260) - 10; y = (int)(R() % 450) - 10; } if (R() % 3000 == 0) ms += R(); if (R() % 5000 == 0) gc_pause(); if (R() % 4000 == 0) { sv.xp += 300; sv.coins += 400; } if (R() % 900 == 0 && g.playing && gm.screen == S_PLAY) { give((int)(R() % (uint32_t)n_ho), (float)(R() % 900)); if (R() % 4 == 0) g.left = 1; }
        F1(d, x + (int)(R() % 9), y + (int)(R() % 9), 1 + (int)(R() % 60)); OK(sv.coins >= 0 && sv.skin < N_SKINS && (sv.owned >> sv.skin & 1) && sv.theme < 4 && sv.mode < 3, "state"); if (gm.screen == S_PLAY) OK(player_level() >= MAP_LEVEL[sv.theme], "played a locked city");
    }
    if (part == 3) {
        static uint8_t b[sizeof(save_t) + 8], a[sizeof(save_t)]; int n = 0; const void *p; F1(0, 0, 0, 16); sv.coins = 777; sv.xp = 900; sv.owned = 0x8001; sv.skin = 15; gm.dirty = 1; p = gc_save(&n); OK(p && n == (int)sizeof a && n <= 512, "size %d", n); memcpy(a, p, sizeof a); OK(!gc_save(&n), "saved twice");
        n = sizeof a; { uint32_t s1 = gc_save_stamp(a, n), s2; OK(s1 > 0, "stamp"); gm.dirty = 1; p = gc_save(&n); s2 = gc_save_stamp(p, n); OK(s2 > s1, "stamp grows"); }
        gc_init(&cf, a, n); OK(sv.coins == 777 && sv.skin == 15 && sv.xp == 900, "comes back"); F1(0, 0, 0, 16);
        for (int i = 0; i < 4000; i++) { memcpy(b, a, sizeof a); int len = n; if (i & 1) b[R() % sizeof a] ^= (uint8_t)(1 + R() % 255); else if (i & 2) len = (int)(R() % (sizeof a + 8)); else for (unsigned k = 0; k < sizeof a; k++) b[k] = (uint8_t)R(); if (len == n && !memcmp(a, b, sizeof a)) continue; OK(!gc_save_stamp(b, len), "took a bad save"); }
        gc_init(&cf, b, n); OK(sv.coins == 40 && sv.owned == 1 && sv.goal[0].want > 0, "fresh start");
        for (int i = 0; i < 300; i++) { save_t t; for (unsigned k = 0; k < sizeof t; k++) ((uint8_t *)&t)[k] = (uint8_t)R(); t.magic = SAVE_MAGIC; t.version = 1; t.size = sizeof t; t.sum = sum_of(&t, SUM_LEN); gc_init(&cf, &t, sizeof t); for (int s = 0; s < 6; s++) { go((int[]){ S_TITLE, S_SKINS, S_GOALS, S_STATS, S_SETUP, S_TITLE }[s]); F1(0, 0, 0, 16); } }
        for (int i = 0; i < 400; i++) { for (int k = 0; k < 3; k++) new_goal(k); OK(sv.goal[0].kind != sv.goal[1].kind && sv.goal[1].kind != sv.goal[2].kind && sv.goal[0].kind != sv.goal[2].kind, "goals repeat"); sv.xp = (int)(R() % 9000); }
    }
    if (part == 4) { static const int S[][3] = { { 240, 432, 1250 }, { 320, 480, 1250 }, { 640, 1136, 1250 }, { 1179, 2556, 1250 }, { 1536, 2048, 1250 }, { 2556, 1179, 1250 }, { 240, 432, 300 }, { 100, 180, 1250 }, { 432, 240, 1250 } };
        for (int k = 0; k < 9; k++) { W = S[k][0]; H = S[k][1]; LIM = cf.max_tris = S[k][2]; gc_init(&cf, 0, 0); for (int i = 0; i < 40; i++) F1(0, 0, 0, 16); sv.theme = k & 3; begin(); for (int i = 0; i < 900; i++) { drive(); if (i == 400) give(0, 400); if (i == 600) give(0, 2000); } finish(); for (int i = 0; i < 250; i++) F1(0, 0, 0, 16); for (int s = S_SKINS; s <= S_SETUP; s++) { go(s); for (int i = 0; i < 5; i++) F1(0, 0, 0, 16); } } }
    if (part == 5) {        /* press the buttons a player would, and see that each does its job */
        float y0; for (int i = 0; i < 90; i++) F1(0, 0, 0, 16); y0 = ui.h - 226;
        OK(!gm.ui_lost, "title is missing %d triangles", r_lost);
        tap(ui.w - 25, y0 + 19); OK(sv.mode == 1, "mode arrow"); tap(25, y0 + 19); OK(sv.mode == 0, "mode arrow back"); tap(ui.w - 25, y0 + 67); OK(sv.theme == 1, "city arrow"); tap(120, y0 + 121); OK(gm.screen == S_TITLE, "a locked city must not start"); tap(25, y0 + 67); OK(sv.theme == 0, "city arrow back");
        tap(36, y0 + 180); OK(gm.screen == S_SKINS, "holes"); tap(90, 80); OK(!(sv.owned & 2) && sv.coins == 40, "cannot afford"); sv.coins = 100; tap(90, 80); OK((sv.owned & 2) && sv.skin == 1 && sv.coins == 40, "buys"); tap(30, 80); OK(sv.skin == 0, "wears"); tap(24, 23); OK(gm.screen == S_TITLE, "back");
        tap(92, y0 + 180); OK(gm.screen == S_GOALS, "goals"); sv.goal[0].done = 1; sv.goal[0].have = sv.goal[0].want; { int k = sv.goal_n, m = sv.coins; F1(0, 0, 0, 16); tap(120, 56 + 69); OK(sv.goal_n == k + 1 && sv.coins > m && !sv.goal[0].done, "claims"); } tap(24, 23);
        tap(148, y0 + 180); OK(gm.screen == S_STATS, "records"); tap(24, 23); tap(204, y0 + 180); OK(gm.screen == S_SETUP, "settings"); tap(180, 93); OK(sv.tilt == 1, "tilting"); tap(60, 93); OK(sv.tilt == 0, "dragging"); tap(ui.w - 25, 194); OK(sv.name == 1, "name"); tap(120, 347); OK(gm.reset == 1, "asks first"); tap(180, 347); OK(sv.name == 1 && !gm.reset, "keeps"); tap(120, 347); tap(60, 347); OK(sv.name == 0 && gm.screen == S_SETUP, "erases"); tap(24, 23);
        tap(120, y0 + 121); OK(gm.screen == S_COUNT, "play"); for (int i = 0; i < 190; i++) F1(0, 0, 0, 16); OK(gm.screen == S_PLAY, "count"); { float x = ho[0].x; for (int i = 0; i < 40; i++) F1(1, 100 + mini(i * 3, 60), 300, 16); OK(ho[0].x > x + 1, "drag right moves right"); x = ho[0].z; for (int i = 0; i < 40; i++) F1(1, 160, 300 - mini(i * 3, 80), 16); OK(ho[0].z < x - 1, "drag up moves up"); F1(0, 0, 0, 16); for (int i = 0; i < 40; i++) F1(0, 0, 0, 16); x = ho[0].x; for (int i = 0; i < 20; i++) F1(0, 0, 0, 16); OK(fabs_(ho[0].x - x) < .05f, "stops on lifting"); }
        tap(ui.w - 18, 17); OK(gm.screen == S_PAUSE, "pause"); { float t = g.left; for (int i = 0; i < 60; i++) F1(0, 0, 0, 16); OK(g.left == t, "time stands still"); } tap(120, ui.h / 2 - 33); OK(gm.screen == S_PLAY, "resume"); ms += 5000; F1(0, 0, 0, 16); OK(gm.screen == S_PAUSE, "pauses when called away"); tap(120, ui.h / 2 + 57); OK(gm.screen == S_TITLE, "quit");
        for (int m = 0; m < 4; m++) { sv.xp = 5000; sv.theme = m; begin(); while (gm.screen == S_COUNT) F1(0, 0, 0, 16); sv.tilt = m & 1; for (int i = 0; i < 30; i++) F1(0, 0, 0, 16); sv.tilt = 0; g.left = .1f; for (int i = 0; i < 260; i++) F1(0, 0, 0, 16); OK(gm.screen == S_RESULT, "result"); OK(!gm.ui_lost, "result is missing %d", r_lost); tap(120, m & 1 ? 40 + 229 : 40 + 269); OK(gm.screen == (m & 1 ? S_COUNT : S_TITLE), "leaves the result"); }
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
    printf("%-26s seed %u: %d checks, %d failed; %d frames, most %d triangles, %d draws; %d frames left something out\n", N[part], cf.seed, checks, fails, frames, maxt, maxd, lostf); return fails != 0;
}
