/* shots.c <dir> [w h]: plays by itself and photographs each screen. */
#include "../core/gulp.c"
#include "soft.h"
static char dir[400]; static int W = 240, H = 432, LIM = 1250; static uint32_t ms = 1000; static const char *bad; static int maxt, maxd, lost; static const gc_list *L;
static void frame(int down, int x, int y) { gc_input in = { .w = W, .h = H, .ms = ms += 16, .down = down, .x = x, .y = y }; int n; L = gc_frame(&in); const char *e = check(L, W, H, LIM); if (e && !bad) { bad = strdup(e); fprintf(stderr, "screen %d: %s\n", gm.screen, e); } if (r_lost > lost) { lost = r_lost; fprintf(stderr, "screen %d lost %d\n", gm.screen, r_lost); } if (r_tris > maxt) maxt = r_tris; if (r_nd > maxd) maxd = r_nd; gc_save(&n); }
static void snap(const char *n) { char p[500]; soft_draw(L); snprintf(p, 500, "%s/%s.bmp", dir, n); soft_save(p); fprintf(stderr, "%-10s %4d triangles %2d draws %d corners, lost %d\n", n, r_tris, r_nd, r_nv, r_lost); }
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
    for (int t = 0; t < N_CITIES; t++) {
        sv.theme = t; sv.mode = t == 3 ? BATTLE : CLASSIC; sv.skin = (int[]){ 0, 12, 10, 14, 18, 13, 21 }[t]; begin(); run(175); if (!t) snap("a_start"); run(420); snprintf(n, 20, "b%d_early", t); snap(n); give(0, 180); run(700); snprintf(n, 20, "c%d_mid", t); snap(n); give(0, 1000); if (!ho[0].alive) spawn(0, 1), g.alive++; run(700); snprintf(n, 20, "d%d_late", t); snap(n); if (gm.screen != S_PLAY) fprintf(stderr, "ended early\n"); if (!t) { go(S_PAUSE); run(10); snap("pause"); go(S_PLAY); }
    }
    give(0, 3000); finish(); run(60); snap("over"); run(200); snap("result");
    for (int m = RUSH; m <= ZEN; m++) { static const char *const N[] = { "m_rush", "m_wish", "m_relax" }; sv.mode = m; sv.theme = m + 1; sv.skin = 16 + m; begin(); run(900); ho[0].power = m - RUSH; ho[0].power_t = 6; run(60); snap(N[m - RUSH]); if (m == HUNT) { finish(); run(260); snap("m_wish_end"); } }
    go(S_SKINS); gm.page = 0; run(5); snap("skins"); gm.page = 1; run(5); snap("skins2"); sv.goal[1].have = sv.goal[1].want / 2; sv.goal[2].have = sv.goal[2].want; sv.goal[2].done = 1; go(S_GOALS); run(5); snap("goals"); gm.record = CLASSIC; go(S_STATS); run(5); snap("stats"); for (int k = 0; k < 3; k++) { gm.tab = k; go(S_SETUP); run(5); snprintf(n, 20, "setup%d", k); snap(n); }
    fprintf(stderr, "most: %d triangles, %d draws; %s\n", maxt, maxd, bad ? bad : "all checks passed");
}
