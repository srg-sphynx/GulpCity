/* nano_test.c: runs nano/gulpcity.c itself against stand-ins for the iPod's functions, and
 * checks the order and size of every graphics call. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "../core/gulp.h"
#define HB_SDK_H
#define HB_GL_H
#define __GL_H__
typedef unsigned GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei; typedef float GLfloat, GLclampf; typedef unsigned char GLboolean; typedef void GLvoid; typedef struct { int x; } hb_fpu_status_t;
enum { GL_FALSE, GL_TRUE, GL_TRIANGLES = 4, GL_ONE = 1, GL_LEQUAL = 0x203, GL_ONE_MINUS_SRC_ALPHA = 0x303, GL_CULL_FACE = 0xB44, GL_LIGHTING = 0xB50, GL_DEPTH_TEST = 0xB71, GL_BLEND = 0xBE2, GL_TEXTURE_2D = 0xDE1, GL_UNPACK_ALIGNMENT = 0xCF5, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_SHORT = 0x1403, GL_FLOAT = 0x1406, GL_MODELVIEW = 0x1700, GL_PROJECTION, GL_RGB = 0x1907, GL_RGBA, GL_SMOOTH = 0x1D01, GL_MODULATE = 0x2100, GL_TEXTURE_ENV_MODE = 0x2200, GL_TEXTURE_ENV = 0x2300, GL_LINEAR = 0x2601, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_DEPTH_BUFFER_BIT = 0x100, GL_COLOR_BUFFER_BIT = 0x4000, GL_VERTEX_ARRAY = 0x8074, GL_NORMAL_ARRAY, GL_COLOR_ARRAY, GL_TEXTURE_COORD_ARRAY = 0x8078, GL_TEXTURE0 = 0x84C0, GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER };
#define NOP(n, a) static void n a { }
NOP(glMatrixMode, (GLenum a)) NOP(glLoadIdentity, (void)) NOP(glShadeModel, (GLenum a)) NOP(glDepthFunc, (GLenum a)) NOP(glActiveTexture, (GLenum a)) NOP(glClientActiveTexture, (GLenum a)) NOP(glTexEnvi, (GLenum a, GLenum b, GLint c)) NOP(glClearDepthf, (float a)) NOP(glPixelStorei, (GLenum a, GLint b)) NOP(glTexParameteri, (GLenum a, GLenum b, GLint c)) NOP(glViewport, (int a, int b, int c, int d)) NOP(glClearColor, (float a, float b, float c, float d))
static int fails, cull = 1, blend, dtest = 1, dmask = 1, bound, up[400], shown[400], lastshown = -99, fr, draws, tris, maxd, maxt, clears, upl; static const uint8_t *vp; static int arr[4];
#define OK(c, m) do { if (!(c)) { fails++; if (fails < 9) printf("  FAIL frame %d: %s\n", fr, m); } } while (0)
static void glEnable(GLenum e) { if (e == GL_CULL_FACE) cull = 1; if (e == GL_BLEND) blend = 1; if (e == GL_DEPTH_TEST) dtest = 1; }
static void glDisable(GLenum e) { if (e == GL_CULL_FACE) cull = 0; if (e == GL_BLEND) blend = 0; if (e == GL_DEPTH_TEST) dtest = 0; }
static void glDepthMask(int m) { dmask = m; } static void glBlendFunc(GLenum a, GLenum b) { OK(a == GL_ONE && b == GL_ONE_MINUS_SRC_ALPHA, "blend function"); }
static void glBindBuffer(GLenum t, GLuint b) { OK(b == 0, "buffers are not used"); }
static void glEnableClientState(GLenum a) { arr[a == GL_VERTEX_ARRAY ? 0 : a == GL_COLOR_ARRAY ? 1 : 2] = 1; } static void glDisableClientState(GLenum a) { if (a != GL_NORMAL_ARRAY) arr[a == GL_VERTEX_ARRAY ? 0 : a == GL_COLOR_ARRAY ? 1 : 2] = 0; }
static void glVertexPointer(int n, GLenum t, int st, const void *p) { OK(n == 4 && st == 28, "vertex layout"); vp = p; } static void glTexCoordPointer(int n, GLenum t, int st, const void *p) { OK(p == vp + 16, "uv"); } static void glColorPointer(int n, GLenum t, int st, const void *p) { OK(p == vp + 24, "colour"); }
static void glClear(GLbitfield b) { OK(dmask, "depth cleared while masked"); clears++; } static GLenum glGetError(void) { return 0; }
static void glBindTexture(GLenum t, GLuint n) { OK(n >= 220 && n < 220 + N_TEX, "texture name"); bound = (int)n; }
static void glTexImage2D(GLenum t, int l, GLenum f, int w, int h, int b, GLenum g, GLenum ty, const void *p) { OK(w * h <= 32768 && !(w & (w - 1)) && !(h & (h - 1)), "texture size"); OK(p != 0, "pixels"); up[bound]++; upl++; volatile int s = 0; for (int i = 0; i < w * h; i++) s += ((const uint16_t *)p)[i]; }
static void glDrawElements(GLenum m, int n, GLenum t, const void *ix)
{
    const uint16_t *i = ix; const float *v; int lo = 65536, hi = 0; draws++; tris += n / 3;
    OK(!cull && arr[0] && arr[1] && arr[2], "arrays or culling"); OK(n > 0 && n <= 768 && n % 3 == 0, "indices"); OK(up[bound] == 1, "texture not uploaded exactly once"); if (!shown[bound]) { OK(n == 6 && fr - lastshown >= 2, "first use of a texture must be a dot, alone"); shown[bound] = 1; lastshown = fr; }
    for (int k = 0; k < n; k++) { if (i[k] < lo) lo = i[k]; if (i[k] > hi) hi = i[k]; v = (const float *)(vp + i[k] * 28); OK(v[3] > 0 && fabsf(v[0]) <= v[3] && fabsf(v[1]) <= v[3] && fabsf(v[2]) <= v[3], "outside the view"); } OK(hi - lo < 384, "vertices"); OK((!blend) == dmask, "depth writes");
}
static uint8_t fs[4][1024]; static int fl[4] = { -1, -1, -1, -1 }, writes, crash; static uint64_t us = 5000000; static int T[3], A[3];
static int fi(const char *p) { return strstr(p, "save0") ? 0 : strstr(p, "save1") ? 1 : 2; }
static int hb_fs_exists(const char *p) { return fl[fi(p)] >= 0; } static int hb_fs_write(const char *p, const void *d, uint32_t n) { int k = fi(p); OK(n <= 1024 && !((uintptr_t)d & 63), "write"); fl[k] = crash ? (int)n / 2 : (int)n; memcpy(fs[k], d, (size_t)fl[k]); writes++; return 1; }
static uint32_t hb_fs_read(const char *p, void *b, uint32_t m) { int k = fi(p); uint32_t n = fl[k] < 0 ? 0 : (uint32_t)fl[k]; if (n > m) n = m; memcpy(b, fs[k], n); return n; } static int hb_fs_mkdir(const char *p) { return 1; }
static uint64_t hb_time_uptime_us(void) { return us += 7; } static uint32_t hb_time_uptime_ms(void) { return (uint32_t)(us / 1000); } static void hb_accel_read_milli_g(int32_t *o) { for (int k = 0; k < 3; k++) o[k] = A[k]; } static int hb_fpu_attach_current_task(hb_fpu_status_t *s) { return 0; }
#include "core/gulp.c"
#include "../nano/hidden.h"
static void run(int n) { while (n--) { clears = draws = tris = 0; fr++; us += 16600; gl_app_frame(240, 432, (uint32_t)fr); OK(clears == 1, "one clear a frame"); OK(dmask && dtest && !blend && !arr[1], "state left behind"); if (draws > maxd) maxd = draws; if (tris > maxt) maxt = tris; } }
static void tapn(int x, int y) { T[0] = x; T[1] = y; T[2] = 1; run(2); T[2] = 0; run(2); }
static void relaunch(void) { memset(up, 0, sizeof up); memset(shown, 0, sizeof shown); lastshown = -99; fr += 100; nano_reset(); gm = (__typeof__(gm)){ 0 }; sv = (save_t){ 0 }; gl_app_init(); run(N_TEX * 3 + 8); }
int main(void)
{
    gl_app_init(); run(N_TEX * 3 + 8); OK(upl == N_TEX, "all textures loaded"); OK(gm.screen == S_TITLE, "title"); run(60);
    sv.coins = 300; tapn(36, 386); OK(gm.screen == S_SKINS, "holes screen"); tapn(90, 80); OK(sv.skin == 1, "bought"); OK(fl[0] > 0, "saved"); tapn(24, 23); tapn(120, 327); OK(gm.screen == S_COUNT, "play"); run(200);
    for (int i = 0; i < 9000 && gm.screen < S_OVER; i++) { T[0] = 120 + (int)(50 * sinf(i * .013f)); T[1] = 300 + (int)(50 * cosf(i * .009f)); T[2] = i % 400 > 5; if (i == 1500) give(0, 700); if (i == 4000) give(0, 1500); run(1); } T[2] = 0; run(300); OK(gm.screen == S_RESULT, "finished"); OK(sv.games == 1, "counted"); OK(refused == 0, "a frame was refused");
    OK(fl[2] > 0, "log"); printf("  log: %.*s", fl[2] > 0 ? fl[2] : 0, (char *)fs[2]);
    { int c = sv.coins, st = (int)sv.stamp, x; relaunch(); OK(sv.coins == c && (int)sv.stamp == st && sv.skin == 1, "save read back"); x = sv.coins;
      crash = 1; gm.dirty = 1; sv.coins += 5; run(1); crash = 0; relaunch(); OK(sv.coins == x, "a half-written save falls back to the one before"); gm.dirty = 1; run(1); relaunch(); OK(sv.coins == x, "and saving goes on"); }
    /* the sensor's own numbers: held at 40 degrees, then the top edge raised, lowered, and each side dipped */
    for (int k = 0; k < 4; k++) {
        static const int UP[] = { 14, -14, 0, 0 }, RIGHT[] = { 0, 0, 14, -14 }; float u = .698f, r; sv.tilt = 1; sv.mode = GOLD; sv.theme = 0; A[0] = 0; A[1] = (int)(-1000 * sinf(u)); A[2] = (int)(1000 * cosf(u)); begin(); run(200);
        u += (float)UP[k] * .01745f; r = (float)RIGHT[k] * .01745f; A[0] = (int)(-1000 * sinf(r)); A[1] = (int)(-1000 * sinf(u) * cosf(r)); A[2] = (int)(1000 * cosf(u) * cosf(r)); run(40);
        OK(UP[k] ? ho[0].dz * (float)UP[k] > 6 : ho[0].dx * (float)RIGHT[k] > 6, "tilting moves it the way it leans"); }
    printf("iPod layer against stand-ins:  %d failed; most %d triangles, %d draws a frame\n", fails, maxt, maxd); return fails != 0;
}
