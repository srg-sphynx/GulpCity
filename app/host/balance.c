/* balance.c: plays whole rounds without drawing and prints how they go. */
#include <stdio.h>
#include "../core/gulp.c"
/* balance [mode]: one mode, or all of them */
int main(int c, char **v)
{
    gc_config cf = { .max_tris = 1250, .seed = 5 }; int only = c > 1 ? v[1][0] - '0' : -1; gc_init(&cf, 0, 0); g.powers = 1; g.rivals = 1;
    for (int mode = 0; mode < N_MODES; mode++) if (only < 0 || only == mode) for (int lvl = 1; lvl <= 21; lvl += 10) {
        float sum[NHOLES] = { 0 }, at[4] = { 0 }, me = 0, pct = 0, len = 0, lists = 0, lo = 1e9f, hi = 0; int size = 0, kills = 0, rank = 0, n = 14, deaths = 0, combo = 0, grab = 0;
        for (int r = 0; r < n; r++) {
            start_round(mode, r % N_CITIES, 0, "ME", (float)lvl, (uint32_t)(r * 7919 + lvl), 0); ho[0].ai = 1; ho[0].skill = .7f;
            int was = 1, s = 0, T = mode == ZEN ? 180 : 600; for (; s < T * 60; s++) { if (mode != ZEN) { g.left -= STEP; if (g.left <= 0) break; } if (mode == HUNT) { int k = nearest_want(); if (k >= 0) { float dx = ob[k].x - ho[0].x, dz = ob[k].z - ho[0].z, l = root(dx * dx + dz * dz); ho[0].ai = 0; if (l > .01f) { l = 1 / maxf(l, 1); ho[0].dx = dx * l; ho[0].dz = dz * l; } } } step_world(); if (was && !ho[0].alive) deaths++; was = ho[0].alive; if (s % 1800 == 1799 && s / 1800 < 4) at[s / 1800] += ho[0].score; if (mode == BATTLE && (g.alive <= 1 || !ho[0].alive)) break; if (alone(mode) && g.gone >= g.total * .985f) break; }
            { float q = mode == RUSH ? s / 60.f : mode == HUNT ? (float)g.lists : 100 * g.gone / g.total; lo = minf(lo, q); hi = maxf(hi, q); }
            len += s / 60.f; lists += (float)g.lists; combo += g.best_combo; grab += g.grabbed;
            for (int k = 0; k < n_ho; k++) sum[ho[k].rank - 1] += ho[k].score; me += ho[0].score; pct += 100 * g.gone / g.total; size += ho[0].level + 1; kills += ho[0].kills; rank += mode == BATTLE && !ho[0].alive ? g.alive + 1 : ho[0].rank;
        }
        printf("%-9s level %2d | me %5.0f (30s %4.0f 60s %4.0f 90s %4.0f) size %4.1f rank %.1f kills %.1f deaths %.1f eaten %2.0f%% length %3.0f lists %.1f (%.0f-%.0f) combo %d power %d |", MODE_NAME[mode], lvl, me / n, at[0] / n, at[1] / n, at[2] / n, size / (float)n, rank / (float)n, kills / (float)n, deaths / (float)n, pct / n, len / n, lists / n, lo, hi, combo / n, grab / n);
        if (!alone(mode)) for (int k = 0; k < NHOLES; k++) printf(" %4.0f", sum[k] / n); printf("\n");
    }
}
