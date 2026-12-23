/* film.c <raw file>: the game plays itself; every second frame is written as 240 x 432 RGB.
 * Nine short scenes: every place once, in different modes, ending with a landmark going down. */
#include "../app/core/gulp.c"
#include "../app/host/soft.h"
static uint32_t ms = 1000; static const gc_list *L; static FILE *out;
static void frame(int down, int x, int y) { gc_input in = { .w = 240, .h = 432, .ms = ms += 16, .down = down, .x = x, .y = y }; L = gc_frame(&in); }
/* a giant well inside the map, not over the player's size if there is such a one */
static int inland(void) { int at = -1; float low = 1e9f; for (int i = 0; i < n_ob; i++) if (giant(ob[i].model) && ob[i].state == MOVE) { float a = ob[i].x - MAP / 2, b = ob[i].z - MAP / 2 - 10, d = a * a + b * b; if (MODEL[ob[i].model].need > ho[0].r) d += 9000; if (d < low) { low = d; at = i; } } return at; }
/* to: the thing it heads for, or -1 to eat what is near */
static void run(int n, int film, int to)
{
    static float x, z;
    while (n--) {
        if (g.playing && gm.screen == S_PLAY && ho[0].alive) { hole_t k = ho[0]; ho[0].dx = x; ho[0].dz = z; ho[0].skill = .95f; steer(0); if (to >= 0) { float a = ob[to].x - ho[0].x, b = ob[to].z - ho[0].z, l = root(a * a + b * b) + .1f; ho[0].dx = a / l; ho[0].dz = b / l; } x = ho[0].dx; z = ho[0].dz; ho[0].dx = k.dx; ho[0].dz = k.dz; if (!gm.joy) frame(1, 120, 324); else frame(1, (int)((gm.jx + x * 24) * ui.s), (int)((gm.jy + z * 24) * ui.s)); }
        else frame(0, 0, 0);
        if (film && n % 2 == 0) { soft_draw(L); for (int k = 0; k < 240 * 432 * 3; k++) fputc((int)(F[k] * 255), out); }
    }
}
int main(int c, char **v)
{
    static const struct { uint8_t theme, mode, skin; int16_t give; uint8_t by; } SCENE[9] = {      /* by: starts near 1 a giant, 2 the landmark */
        { DOWNTOWN, BATTLE, 0, 30, 0 }, { SPOOKY, BATTLE, 10, 90, 1 }, { SWEETS, GOLD, 13, 60, 0 }, { JUNGLE, ULTIMATE, 18, 170, 1 }, { NEON, MONSTERS, 14, 60, 1 }, { SNOW, BATTLE, 9, 260, 2 }, { FAIR, HOLE, 15, 0, 0 }, { CANYON, FLOATY, 20, 200, 0 }, { BEACH, ULTIMATE, 12, 2050, 2 } };
    gc_config cf = { .max_tris = 1250, .seed = 41 }; (void)c; out = fopen(v[1], "wb"); gc_init(&cf, 0, 0); soft_init(240, 432); sv.xp = 2000; sv.coins = 512; sv.seen = 1;
    for (int t = 0; t < 9; t++) {
        int to = -1; sv.theme = SCENE[t].theme; sv.mode = SCENE[t].mode; sv.skin = SCENE[t].skin; begin(); run(260, 0, -1); give(0, SCENE[t].give); run(120, 0, -1);
        if (SCENE[t].by) { to = SCENE[t].by == 1 ? inland() : g.mark; ho[0].x = ob[to].x + (SCENE[t].by == 1 ? 5 : 1); ho[0].z = clampf(ob[to].z + (SCENE[t].by == 1 ? 14 : 26), 6, MAP - 6); gm.cx = ho[0].x; gm.cz = ho[0].z; run(t == 8 ? 80 : SCENE[t].by == 1 ? 24 : 60, 0, t == 8 ? -1 : to); if (t == 8) { ho[0].x = ob[to].x; ho[0].z = ob[to].z + 22; } }
        run(150, 1, SCENE[t].by == 2 && t != 8 ? -1 : to);
    }
    fclose(out); return 0;
}
