/* shots.c <dir> [w h]: plays by itself and photographs each screen. */
#include "../core/gulp.c"
#include "soft.h"
static char dir[400]; static int W = 240, H = 432, LIM = 1250; static uint32_t ms = 1000; static const char *bad; static int maxt, maxd, lost; static const gc_list *L;
static void frame(int down, int x, int y) { gc_input in = { .w = W, .h = H, .ms = ms += 16, .down = down, .x = x, .y = y }; int n; L = gc_frame(&in); const char *e = check(L, W, H, LIM); if (e && !bad) { bad = strdup(e); fprintf(stderr, "screen %d: %s\n", gm.screen, e); } if (r_lost > lost) { lost = r_lost; fprintf(stderr, "screen %d lost %d\n", gm.screen, r_lost); } if (r_tris > maxt) maxt = r_tris; if (r_nd > maxd) maxd = r_nd; gc_save(&n); }
static void snap(const char *n) { char p[500]; soft_draw(L); snprintf(p, 500, "%s/%s.bmp", dir, n); soft_save(p); fprintf(stderr, "%-10s %4d triangles %2d draws %d corners, lost %d\n", n, r_tris, r_nd, r_nv, r_lost); }
/* a giant well inside the map, not over the player's size if there is such a one */
static int inland(void) { int at = -1; float low = 1e9f; for (int i = 0; i < n_ob; i++) if (giant(ob[i].model) && ob[i].state == MOVE) { float a = ob[i].x - MAP / 2, b = ob[i].z - MAP / 2 - 10, d = a * a + b * b; if (MODEL[ob[i].model].need > ho[0].r) d += 9000; if (d < low) { low = d; at = i; } } return at; }
static void run(int n)
{
    static float x, z;
    while (n--) {
        if (g.playing && gm.screen == S_PLAY && ho[0].alive) { hole_t k = ho[0]; ho[0].dx = x; ho[0].dz = z; ho[0].skill = .9f; for (int i = 0; i < 1; i++) steer(0); x = ho[0].dx; z = ho[0].dz; ho[0].dx = k.dx; ho[0].dz = k.dz; if (!gm.joy) frame(1, W / 2, H * 3 / 4); else frame(1, (int)((gm.jx + x * 24) * ui.s), (int)((gm.jy + z * 24) * ui.s)); }
        else frame(0, 0, 0);
    }
}
int main(int c, char **v)
{
    char n[20]; strcpy(dir, v[1]); if (c > 3) { W = atoi(v[2]); H = atoi(v[3]); LIM = c > 4 ? atoi(v[4]) : LIM; }
    gc_config cf = { .max_tris = LIM, .seed = 77 }; gc_init(&cf, 0, 0); soft_init(W, H); sv.xp = 2000; sv.coins = 512; sv.owned = 0x1f05; sv.seen = 1;
    run(60); snap("title");
    for (int m = 1; m < N_MODES; m++) { sv.mode = (uint8_t)m; if (m >= N_MAIN) sv.twist = (uint8_t)m; run(30); if (m == MONSTERS || m == HOLE) { snprintf(n, 20, "title%d", m); snap(n); } }
    for (int t = 0; t < N_CITIES; t++) sv.stars[JOURNEY][t] = 1;
    for (int t = 0; t < N_CITIES; t++) {
        sv.theme = (uint8_t)t; sv.mode = t == 3 ? BATTLE : t & 1 ? ULTIMATE : BATTLE; sv.skin = (uint8_t[]){ 0, 12, 10, 14, 18, 13, 15, 16, 21 }[t]; begin(); run(175); if (!t) snap("a_start"); run(420); snprintf(n, 20, "b%d_early", t); snap(n); { int o; if (ho[0].score < 90) give(0, 90 - ho[0].score); run(130); o = inland(); if (o >= 0) { ho[0].x = ob[o].x + (ob[o].x > MAP / 2 ? -3 : 3); ho[0].z = clampf(ob[o].z + 10, 6, MAP - 6); gm.cx = ho[0].x; gm.cz = ho[0].z; } run(16); g.level_up = gm.show = 0; frame(0, 0, 0); snprintf(n, 20, "g%d_giant", t); snap(n); } give(0, 120); run(460); snprintf(n, 20, "c%d_mid", t); snap(n);
        ho[0].x = ob[g.mark].x - 4; ho[0].z = ob[g.mark].z + 22; gm.cx = ho[0].x; gm.cz = ho[0].z; run(40); g.level_up = gm.show = 0; frame(0, 0, 0); snprintf(n, 20, "e%d_mark", t); snap(n); give(0, 1000); if (!ho[0].alive) spawn(0, 1), g.alive++; run(500); snprintf(n, 20, "d%d_late", t); snap(n); if (!t) { go(S_PAUSE); run(10); snap("pause"); go(S_PLAY); }
    }
    sv.mode = BATTLE; sv.theme = 0; begin(); run(200); give(0, 3000); step_world(); finish(); run(60); snap("over"); run(200); snap("result");
    sv.mode = JOURNEY; sv.theme = SPOOKY; sv.stars[JOURNEY][BEACH] = 0; begin(); run(80); snap("j_count"); run(900); snap("j_play"); for (int k = 0; k < N_MODELS; k++) g.count[k] = 50; g.giants = 3; run(60); snap("j_over"); run(200); snap("j_result");
    for (int m = ULTIMATE; m < N_MODES; m++) { static const char *const N[] = { 0, 0, "m_ultimate", "m_hole", "m_monsters", "m_gold", "m_bombs", "m_floaty", "m_rush", "m_wish" }; static const uint8_t T[] = { 0, 0, BEACH, DOWNTOWN, DOWNTOWN, SWEETS, CANYON, FAIR, RUSH, HUNT }; sv.mode = (uint8_t)m; sv.theme = T[m] % N_CITIES; sv.skin = (uint8_t)(14 + m); begin(); run(m == RUSH ? 500 : 700); if (m == GOLD) for (int i = 0; i < 900; i++) { int k = 0; for (int q = 0; q < n_ob; q++) k += ob[q].model == M_COIN && ob[q].state == STILL && ob[q].x > cam.l + 4 && ob[q].x < cam.r - 4 && ob[q].z > cam.n + 8 && ob[q].z < cam.s - 6; if (k > 19) break; run(1); } if (m == MONSTERS) { int o; give(0, 60); run(60); o = inland(); if (o >= 0) { ho[0].x = ob[o].x + 3; ho[0].z = clampf(ob[o].z + 8, 6, MAP - 6); gm.cx = ho[0].x; gm.cz = ho[0].z; } run(-40 + 46); } if (m > BOMBS) { ho[0].power = m - FLOATY; ho[0].power_t = 6; } if (m != GOLD) run(60); g.level_up = 0; snap(N[m]);
        if (m == ULTIMATE) { give(0, 2000); ho[0].x = ob[g.mark].x; ho[0].z = ob[g.mark].z + 18; gm.cx = ho[0].x; gm.cz = ho[0].z; for (int i = 0; i < 400 && !g.end; i++) { ho[0].x = ob[g.mark].x; ho[0].z = maxf(ob[g.mark].z, ho[0].z - .1f); frame(0, 0, 0); } run(90); snap("m_finale"); run(400); snap("m_ultimate_end"); }
        if (m == HOLE) { give(0, 1500); run(400); snap("m_hole_late"); } if (m == HUNT) { ho[0].power = FREEZE; ho[0].power_t = 5; run(10); snap("m_freeze"); finish(); run(260); snap("m_wish_end"); } if (m == RUSH) { ho[0].power = TURBO; ho[0].power_t = 5; run(10); snap("m_turbo"); } }
    go(S_SKINS); gm.page = 0; run(5); snap("skins"); gm.page = 1; run(5); snap("skins2"); sv.goal[1].have = sv.goal[1].want / 2; sv.goal[2].have = sv.goal[2].want; sv.goal[2].done = 1; go(S_GOALS); run(5); snap("goals"); gm.record = BATTLE; go(S_STATS); run(5); snap("stats"); for (int k = 0; k < 3; k++) { gm.tab = k; go(S_SETUP); run(5); snprintf(n, 20, "setup%d", k); snap(n); }
    fprintf(stderr, "most: %d triangles, %d draws; %s\n", maxt, maxd, bad ? bad : "all checks passed");
}
