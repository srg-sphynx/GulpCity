/* balance.c: plays whole rounds without drawing and prints how they go. */
#include <stdio.h>
#include <stdlib.h>
#include "../core/gulp.c"
/* balance [mode]: one mode, or all of them */
int main(int c, char **v)
{
    gc_config cf = { .max_tris = 1250, .seed = 5 }; int only = c > 1 ? atoi(v[1]) : -1; gc_init(&cf, 0, 0); g.powers = 1; g.rivals = 1;
    for (int mode = 0; mode < N_MODES; mode++) if (only < 0 || only == mode) for (int lvl = 1; lvl <= 21; lvl += 10) {
        float sum[NHOLES] = { 0 }, at[4] = { 0 }, me = 0, pct = 0, len = 0, lists = 0, lo = 1e9f, hi = 0; int size = 0, kills = 0, rank = 0, n = 18, st[4] = { 0 }, cash = 0, deaths = 0, combo = 0, grab = 0;
        for (int r = 0; r < n; r++) {
            start_round(mode, r % N_CITIES, 0, "ME", (float)lvl, (uint32_t)(r * 7919 + lvl), 0); ho[0].ai = 1; ho[0].skill = .7f;
            int was = 1, s = 0; sv.mode = (uint8_t)mode; sv.theme = (uint8_t)(r % N_CITIES);
            for (; s < 420 * 60; s++) {
                int go_for = -9; g.left += timed(mode) ? -STEP : STEP; if (timed(mode) && g.left <= 0) break;
                if (mode == HUNT) go_for = nearest(g.want); if (mode == GOLD) go_for = nearest(M_COIN); if (mode == MONSTERS && ho[0].r > 3.5f) go_for = nearest(-1); if (mode == ULTIMATE && ho[0].r >= MODEL[MARK[g.theme]].need) go_for = g.mark;
                if (mode == JOURNEY) for (int k = 2; k >= 0; k--) { int q = STAGE[g.stage].kind[k]; if (stage_have(k) >= STAGE[g.stage].n[k]) continue; int o = q == Q_GIANTS ? nearest(-1) : q >= Q_THING ? nearest(q - Q_THING) : -1; if (o >= 0 && MODEL[ob[o].model].need < ho[0].r) go_for = o; }
                ho[0].ai = go_for < 0; if (go_for >= 0) { float dx = ob[go_for].x - ho[0].x, dz = ob[go_for].z - ho[0].z, l = root(dx * dx + dz * dz); if (l > .01f) { l = 1 / maxf(l, 1); ho[0].dx = dx * l; ho[0].dz = dz * l; } }
                step_world(); if (was && !ho[0].alive) deaths++; was = ho[0].alive; if (s % 1800 == 1799 && s / 1800 < 4) at[s / 1800] += ho[0].score;
                if (mode == BATTLE && (is_out() || still_in() <= 1)) break; if (mode == JOURNEY && stage_done() == 3) break; if (mode == ULTIMATE && g.end > 0 && g.end < .01f) break; if (alone(mode) && mode != ULTIMATE && g.gone >= g.total * .985f) break; }
            sv.best[mode][sv.theme] = 0; sv.paid = gm.cfg.day; finish(); { float q = (float)gm.res_value; lo = minf(lo, q); hi = maxf(hi, q); lists += q; st[gm.res_stars]++; cash += gm.res_coins; if (c > 2) printf("   %s %d (%d stars, %d s)\n", MAP_NAME[sv.theme], gm.res_value, gm.res_stars, s / 60); }
            len += s / 60.f; combo += g.best_combo; grab += g.grabbed;
            for (int k = 0; k < n_ho; k++) sum[ho[k].rank - 1] += ho[k].score; me += ho[0].score; pct += 100 * g.gone / g.total; size += ho[0].level + 1; kills += ho[0].kills; rank += gm.res_rank;
        }
        printf("%-13s level %2d | me %5.0f (30s %4.0f 60s %4.0f 90s %4.0f) size %4.1f rank %.1f kills %.1f deaths %.1f eaten %2.0f%% length %3.0f value %.1f (%.0f-%.0f) stars %d/%d/%d/%d coins %d combo %d power %d |", MODE_NAME[mode], lvl, me / n, at[0] / n, at[1] / n, at[2] / n, size / (float)n, rank / (float)n, kills / (float)n, deaths / (float)n, pct / n, len / n, lists / n, lo, hi, st[0], st[1], st[2], st[3], cash / n, combo / n, grab / n);
        if (!alone(mode)) for (int k = 0; k < NHOLES; k++) printf(" %4.0f", sum[k] / n); printf("\n");
    }
}
