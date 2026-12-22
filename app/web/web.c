/* web.c: Gulp City in a browser. The whole game is ../core; docs/game/game.js supplies touch,
 * keys, tilt and time, and draws the lists with WebGL. Built by build.sh in this folder. */
#include "../core/gulp.c"
#define EXPORT(n) __attribute__((export_name(#n), visibility("default"))) n
static uint8_t box[1024]; static int info[4];
uint8_t *EXPORT(web_box)(void) { return box; }                      /* the stored save goes in here */
int     *EXPORT(web_info)(void) { return info; }
void     EXPORT(web_init)(int saved, uint32_t seed, int day) { gc_config c = { .max_tris = 9000, .seed = seed, .day = day }; gc_init(&c, saved ? box : 0, saved); }
const gc_list *EXPORT(web_frame)(int w, int h, uint32_t ms, int down, int x, int y, int tilt, float tx, float ty, float tz)
{ gc_input in = { .w = w, .h = h, .ms = ms, .down = down, .x = x, .y = y, .has_tilt = tilt, .tilt_x = tx, .tilt_y = ty, .tilt_z = tz }; return gc_frame(&in); }
const void *EXPORT(web_save)(void) { return gc_save(&info[0]); }    /* its size is in info[0] */
const uint16_t *EXPORT(web_texture)(int t) { return gc_texture(t, &info[0], &info[1], &info[2]); }
int      EXPORT(web_textures)(void) { return N_TEX; }
int      EXPORT(web_playing)(void) { return gm.screen == S_PLAY; }
float    EXPORT(web_at)(int axis) { return axis ? ho[0].z : ho[0].x; }      /* where the player is, for the tests */
int      EXPORT(web_tilting)(void) { return sv.tilt; }
void     EXPORT(web_pause)(void) { gc_pause(); }
