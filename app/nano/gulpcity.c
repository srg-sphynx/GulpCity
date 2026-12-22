/* gulpcity.c: Gulp City on the iPod nano. Gives the game touch, tilt and time, draws the
 * lists it returns with OpenGL ES 1.1, and keeps the save. The rules the graphics driver
 * needs are met in core/r.h; this file adds two of its own:
 *   - each texture is first drawn alone, as a dot, a few frames apart, while loading
 *   - a frame that breaks a limit is not submitted at all */
#include "hb_sdk.h"
#include "hb_gl_surface.h"
#include "hb_surface_input.h"
#include "gl.h"
#include "../core/gulp.h"

#define DIR       "/Data/GulpCity"
#define TRIANGLES 1250
#define NAME(t)   (220u + (unsigned)(t))    /* fixed names, so that relaunching reuses rather than leaks */
#ifndef GL_UNSIGNED_SHORT_4_4_4_4
#define GL_UNSIGNED_SHORT_4_4_4_4 0x8033
#endif
#ifndef GL_UNSIGNED_SHORT_5_6_5
#define GL_UNSIGNED_SHORT_5_6_5 0x8363
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

static uint8_t  file[2][512] __attribute__((aligned(64)));
static int      stage, started, slot, awake_set;
static uint32_t awake_at, log_at, frames, slow, worst, errors, first_error, most, last_ms, work_max, refused;
static uint64_t work_sum;
static char     line[700] __attribute__((aligned(64))); static uint32_t ln;

static void log_text(const char *s) { while (*s && ln < sizeof line - 1) line[ln++] = *s++; }
static void log_num(uint32_t v) { char b[11]; int n = 0; do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && ln < sizeof line - 1) line[ln++] = b[--n]; }
/* One small text file, rewritten at a few moments: how fast it runs and what the driver said. */
static void report(void)
{
    uint32_t f = frames ? frames : 1, span = hb_time_uptime_ms() - log_at;
    log_text("frames "); log_num(frames); log_text(" in "); log_num(span); log_text(" ms, work avg "); log_num((uint32_t)(work_sum / 1000u) * 10u / f); log_text("/10 ms, max "); log_num(work_max); log_text(" us, over 40 ms "); log_num(slow);
    log_text(", longest gap "); log_num(worst); log_text(" ms, triangles "); log_num(most); log_text(", gl errors "); log_num(errors); log_text(" (first "); log_num(first_error); log_text("), refused "); log_num(refused); log_text("\n");
    hb_fs_write(DIR "/log.txt", line, ln);
    frames = slow = worst = work_max = 0; work_sum = 0; log_at = hb_time_uptime_ms();
}
/* The screen would dim during a round of tilting. Same call as the other games here. */
static void keep_awake(uint32_t now)
{
    typedef void *(*instance_fn)(void); typedef void (*event_fn)(void *, int); void *m;
    if (awake_set && now - awake_at < 10000u) return;
    awake_set = 1; awake_at = now;
    m = ((instance_fn)(0x0842ae80u | 1u))();
    if (m) ((event_fn)(0x084069d8u | 1u))(m, 4);
}
static void load(void)
{
    static const char *const F[2] = { DIR "/save0.bin", DIR "/save1.bin" };
    gc_config c = { .max_tris = TRIANGLES }; uint32_t n[2], s[2]; int best;
    for (int i = 0; i < 2; i++) { n[i] = hb_fs_exists(F[i]) ? hb_fs_read(F[i], file[i], sizeof file[i]) : 0; s[i] = gc_save_stamp(file[i], (int)n[i]); }
    best = s[1] > s[0];
    slot = s[best] ? !best : 0;             /* write over the older one next */
    c.seed = (uint32_t)hb_time_uptime_us() | 1u;
    gc_init(&c, s[best] ? file[best] : 0, (int)n[best]);
}
static void save(void)
{
    int n; const void *p = gc_save(&n);
    if (!p || n > (int)sizeof file[0]) return;
    __builtin_memcpy(file[slot], p, (unsigned)n);
    hb_fs_write(slot ? DIR "/save1.bin" : DIR "/save0.bin", file[slot], (uint32_t)n);
    slot ^= 1;
}
static void state(const gc_vtx *v)
{
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_CULL_FACE); glDisable(GL_LIGHTING); glShadeModel(GL_SMOOTH); glDepthFunc(GL_LEQUAL);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0); glClientActiveTexture(GL_TEXTURE0); glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(4, GL_FLOAT, sizeof *v, &v->x); glTexCoordPointer(2, GL_FLOAT, sizeof *v, &v->u); glColorPointer(4, GL_UNSIGNED_BYTE, sizeof *v, &v->rgba);
}
static void restore(void)                   /* the system draws with this context too */
{
    glDisableClientState(GL_COLOR_ARRAY); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
    for (int k = 0; k < 8; k++) { GLenum e = glGetError(); if (!e) break; if (!errors++) first_error = e; }
}
static void clear(int w, int h, float r, float g, float b) { glViewport(0, 0, w, h); glClearColor(r, g, b, 1.f); glClearDepthf(1.f); glDepthMask(GL_TRUE); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
static void upload(int t)
{
    int w, h, a; const uint16_t *p = gc_texture(t, &w, &h, &a);
    glBindTexture(GL_TEXTURE_2D, NAME(t)); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, a ? GL_RGBA : GL_RGB, w, h, 0, a ? GL_RGBA : GL_RGB, a ? GL_UNSIGNED_SHORT_4_4_4_4 : GL_UNSIGNED_SHORT_5_6_5, p);
}
/* Loading: frame by frame, upload a texture, then draw it as a dot. The dots line up as the
 * progress display. */
static void loading(int w, int h)
{
    static gc_vtx v[4]; static const uint16_t I[6] = { 0, 1, 2, 0, 2, 3 }; int t = stage / 3, k = stage % 3;
    clear(w, h, .16f, .105f, .47f);
    if (k == 0) upload(t);
    if (k == 2) {
        float x = -.62f + 1.24f * (float)t / (float)(N_TEX - 1), y = 0, rx = .03f, ry = .03f * (float)w / (float)h;
        for (int i = 0; i < 4; i++) v[i] = (gc_vtx){ x + (i == 1 || i == 2 ? rx : -rx), y + (i > 1 ? ry : -ry), 0, 1, .4f + (i == 1 || i == 2 ? .02f : 0), .3f + (i > 1 ? .02f : 0), 0xffffffffu };
        state(v); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glBindTexture(GL_TEXTURE_2D, NAME(t)); glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, I);
    }
    restore(); stage++;
}

void gl_app_init(void) { }                  /* .bss is cleared before every launch; files wait for the first frame */

void gl_app_frame(int w, int h, uint32_t frame)
{
    hb_fpu_status_t fpu; hb_spoint_t t = { 0, 0, 0 }; int32_t a[3] = { 0, 0, 0 }; gc_input in; const gc_list *l; uint32_t now, gap, us; uint64_t t0; int tris = 0, ok = 1;
    (void)frame;
    if (hb_fpu_attach_current_task(&fpu) < 0) return;
    if (!started) { started = 1; hb_fs_mkdir("/Data"); hb_fs_mkdir(DIR); load(); log_at = hb_time_uptime_ms(); clear(w, h, .16f, .105f, .47f); restore(); return; }
    if (stage < N_TEX * 3) { loading(w, h); last_ms = hb_time_uptime_ms(); return; }

    t0 = hb_time_uptime_us(); now = hb_time_uptime_ms(); gap = now - last_ms; last_ms = now;
    keep_awake(now);
    hb_surface_touch_read(&t); hb_accel_read_milli_g(a);
    /* the sensor reports the push that holds the iPod up, the opposite of gravity; its y axis runs
     * down the screen (found on a real one: the SDK's note says up) and z comes out of it */
    in = (gc_input){ .w = w, .h = h, .ms = now, .down = t.down, .x = t.x, .y = t.y, .has_tilt = 1, .tilt_x = (float)-a[0] * .001f, .tilt_y = (float)-a[1] * .001f, .tilt_z = (float)a[2] * .001f };
    l = gc_frame(&in);

    for (int d = 0; d < l->nd; d++) { tris += l->d[d].ni / 3; if (l->d[d].nv > 384 || l->d[d].ni > 768 || l->d[d].tex >= N_TEX) ok = 0; }
    if (tris > TRIANGLES) ok = 0;
    clear(w, h, l->clear[0], l->clear[1], l->clear[2]);
    if (ok) {
        int blend = -1, depth = -1, tex = -1;
        state(l->v);
        for (int d = 0; d < l->nd; d++) {
            const gc_draw *q = &l->d[d];
            if (q->blend != blend) { blend = q->blend; if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND); glDepthMask(blend ? GL_FALSE : GL_TRUE); }
            if (q->depth != depth) { depth = q->depth; if (depth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); }
            if (q->tex != tex) { tex = q->tex; glBindTexture(GL_TEXTURE_2D, NAME(tex)); }
            glDrawElements(GL_TRIANGLES, q->ni, GL_UNSIGNED_SHORT, l->i + q->i0);
        }
    } else refused++;
    restore();
    save();

    us = (uint32_t)(hb_time_uptime_us() - t0); frames++; work_sum += us;
    if (us > work_max) work_max = us;
    if (gap > worst && gap < 1500) worst = gap;
    if (gap > 40) slow++;
    if ((uint32_t)tris > most) most = (uint32_t)tris;
    if (ln < sizeof line - 240 && now - log_at > (ln ? 45000u : 12000u)) report();    /* four lines at most: writing stalls the iPod */
}
