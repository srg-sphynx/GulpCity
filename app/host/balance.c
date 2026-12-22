/* balance.c: plays whole rounds without drawing and prints how they go. */
#include <stdio.h>
#include "../core/gulp.c"
int main(void)
{
    gc_config cf = { .max_tris = 1250, .seed = 5 }; gc_init(&cf, 0, 0);
    for (int mode = 0; mode < 3; mode++) for (int lvl = 1; lvl <= 21; lvl += 10) {
        float sum[NHOLES] = { 0 }, at[4] = { 0 }, me = 0, pct = 0, len = 0; int size = 0, kills = 0, rank = 0, n = 16, deaths = 0;
        for (int r = 0; r < n; r++) {
            start_round(mode, r & 3, 0, "ME", (float)lvl, (uint32_t)(r * 7919 + lvl), 0); ho[0].ai = 1; ho[0].skill = .7f;
            int was = 1, T = (int)g.left; for (int s = 0; s < T * 60; s++) { step_world(); if (was && !ho[0].alive) deaths++; was = ho[0].alive; if (s % 1800 == 1799 && s / 1800 < 4) at[s / 1800] += ho[0].score; if (mode == BATTLE && (g.alive <= 1 || !ho[0].alive)) { len += s / 60.f; break; } if (s == T * 60 - 1) len += T; }
            for (int k = 0; k < n_ho; k++) sum[ho[k].rank - 1] += ho[k].score; me += ho[0].score; pct += 100 * g.gone / g.total; size += ho[0].level + 1; kills += ho[0].kills; rank += mode == BATTLE && !ho[0].alive ? g.alive + 1 : ho[0].rank;
        }
        printf("mode %d level %2d | me %5.0f (30s %4.0f 60s %4.0f 90s %4.0f) size %4.1f rank %.1f kills %.1f deaths %.1f eaten %2.0f%% length %3.0f | standings", mode, lvl, me / n, at[0] / n, at[1] / n, at[2] / n, size / (float)n, rank / (float)n, kills / (float)n, deaths / (float)n, pct / n, len / n);
        for (int k = 0; k < NHOLES; k++) printf(" %4.0f", sum[k] / n); printf("  things %d points %.0f\n", n_ob, g.total);
    }
}
