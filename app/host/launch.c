/* launch.c: runs the finished .hbapp as the iPod would. This is an ARM Linux program (run it
 * with host/launch.sh): it loads the file the way sdk/hb_reloc.c does, enters it the way the
 * launcher does, in Thumb state, and stands in for the firmware at the firmware's own
 * addresses. Any other firmware address, or a crash, is reported and fails. */
#include <stdint.h>
#include "hb_shared.h"
#include "gulp.h"
static long sys(long n, long a, long b, long c, long d, long e, long f) { register long r7 asm("r7") = n; register long r0 asm("r0") = a; register long r1 asm("r1") = b; register long r2 asm("r2") = c; register long r3 asm("r3") = d; register long r4 asm("r4") = e; register long r5 asm("r5") = f; asm volatile("svc 0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory", "lr"); return r0; }
void *memset(void *p, int v, unsigned n) { unsigned char *b = p; while (n--) *b++ = (unsigned char)v; return p; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }
static void say(const char *s) { int n = 0; while (s[n]) n++; sys(4, 1, (long)s, n, 0, 0, 0); }
static void hex(uint32_t v) { char b[12] = "0x00000000 "; for (int i = 0; i < 8; i++) b[9 - i] = "0123456789abcdef"[v >> (i * 4) & 15]; say(b); }
static void dec(uint32_t v) { char b[12]; int i = 11; b[i] = 0; do b[--i] = (char)('0' + v % 10); while (v /= 10); say(b + i); }
static void quit(int c) { sys(248, c, 0, 0, 0, 0, 0); }
static void *map(uint32_t at, uint32_t n) { long r = sys(192, (long)at, (long)n, 7, 0x32 | (at ? 0x100000 : 0), -1, 0); if (at && (uint32_t)r != at) { say("cannot map "); hex(at); hex((uint32_t)r); quit(3); } return (void *)r; }

static uint32_t base, frame, calls, tris, most, draws, mdraws, errors, uploads, arrays, blend_on, bound, alloc_at = 0x0a800000; static const uint8_t *vptr; static uint32_t vstride;
static uint8_t up[400], shown[400];
static void bad(const char *w, uint32_t v) { if (errors++ < 12) { say("  FAIL frame "); dec(frame); say(": "); say(w); say(" "); hex(v); say("\n"); } }
static void crash(int sig, int *info, uint32_t *uc) { (void)info; say("  CRASH, signal "); dec((uint32_t)sig); say(" in frame "); dec(frame); say(" at "); hex(uc[5 + 3 + 15]); say("offset in app "); hex(uc[5 + 3 + 15] - base); say("lr offset "); hex(uc[5 + 3 + 14] - base); say("address "); hex((uint32_t)info[3]); say("\n"); quit(2); }
static uint32_t f0(void) { calls++; return 0; } static uint32_t f1(void) { calls++; return 1; }
static uint8_t gc[0x3000] __attribute__((aligned(8)));
static void *fgc(void) { *(uint32_t *)(gc + 0x1490) = 0x101; return gc; }
static void fenable(uint32_t c) { if (c == 0xBE2) blend_on = 1; if (c == 0xB44) bad("culling is on", c); } static void fdisable(uint32_t c) { if (c == 0xBE2) blend_on = 0; }
static void fbind(void *g, uint32_t t, uint32_t n) { (void)g; (void)t; if (n < 220 || n >= 220 + N_TEX) bad("texture name", n); else bound = n; }
static void fimg(void *g, uint32_t t, int l, int f, int w, int h, int b, uint32_t fm, uint32_t ty, const uint16_t *p) { volatile uint32_t s = 0; (void)g; (void)t; (void)l; (void)f; (void)b; (void)fm; if (w * h > 32768 || (ty != 0x8033 && ty != 0x8363)) bad("texture", ty); for (int i = 0; i < w * h; i++) s += p[i]; up[bound] = 1; uploads++; }
static void fvp(void *g, int n, uint32_t t, uint32_t st, const void *p) { (void)g; if (n != 4 || t != 0x1406) bad("vertex format", t); vptr = p; vstride = st; }
static void fen(void *g, uint32_t a) { (void)g; arrays |= 1u << (a & 15); } static void fdis(void *g, uint32_t a) { (void)g; arrays &= ~(1u << (a & 15)); }
static void fqueue(void *q, uint32_t *cmd)          /* an indexed draw reaches the graphics thread */
{
    uint32_t n = cmd[2]; const uint16_t *ix = (const uint16_t *)cmd[4]; uint32_t lo = 65535, hi = 0; (void)q;
    if (cmd[0] != (uint32_t)gc || cmd[1] != 4 || cmd[3] != 0x1403 || !n || n > 768 || n % 3) bad("draw", n);
    if ((arrays & 0x150) != 0x150 && (arrays & 0x150) != 0x140) bad("arrays", arrays);
    if (!up[bound]) bad("texture not loaded", bound); if (!shown[bound] && n != 6) bad("first use of a texture not alone", bound); shown[bound] = 1;
    for (uint32_t i = 0; i < n; i++) { const float *v; if (ix[i] < lo) lo = ix[i]; if (ix[i] > hi) hi = ix[i]; v = (const float *)(vptr + ix[i] * vstride); float w = v[3] * 1.00001f; if (!(w > 0) || !(v[0] <= w && v[0] >= -w && v[1] <= w && v[1] >= -w && v[2] <= w && v[2] >= -w)) bad("corner outside the view", ix[i]); }
    if (hi - lo >= 384) bad("corners in a draw", hi - lo + 1); tris += n / 3; draws++;
}
/* a disk of four files */
static struct { char name[40]; uint8_t d[4096]; uint32_t n; } fl[4]; static int cur; static uint32_t pos, made, wrote;
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int find(const char *p) { for (int i = 0; i < 4; i++) if (fl[i].name[0] && same(fl[i].name, p)) return i; return -1; }
static uint32_t fexists(const char *p, int v) { (void)v; return find(p) >= 0; }
static uint32_t fmkdir(const char *p, int v) { (void)p; (void)v; made++; return 0; }
static void fopen_(void *o, const char *p) { (void)o; cur = find(p); if (cur < 0) for (cur = 0; fl[cur].name[0]; cur++) if (cur == 3) { bad("files", 0); return; } for (int i = 0; i < 39 && (fl[cur].name[i] = p[i]); i++) { } pos = 0; }
static int fread_(void *o, uint32_t n, void *b, uint32_t *got) { (void)o; if (n > fl[cur].n - pos) n = fl[cur].n - pos; memcpy(b, fl[cur].d + pos, n); pos += n; *got = n; return 0; }
static int fwrite_(void *o, uint32_t n, const void *b, uint32_t *put) { (void)o; if (pos + n > 4096) { bad("write", n); return 1; } memcpy(fl[cur].d + pos, b, n); pos += n; if (pos > fl[cur].n) fl[cur].n = pos; *put = n; wrote++; return 0; }
static int ftrunc_(void *o, uint32_t n) { (void)o; fl[cur].n = n; return 0; } static int fsize_(const char *p, uint64_t *s, int v) { int i = find(p); (void)v; *s = i < 0 ? 0 : fl[i].n; return i < 0; }
static void *falloc(uint32_t n) { uint32_t r = alloc_at; alloc_at += (n + 63) & ~63u; return (void *)r; }
static void ftrace(const char *t, uint32_t a, uint32_t b) { (void)t; (void)a; (void)b; }

#define HALF(a, v) (*(volatile uint16_t *)(uintptr_t)(a) = (uint16_t)(v))
static void stub(uint32_t at, void *to) { uint32_t p = at; if (p & 2) { HALF(p, 0xbf00); p += 2; } HALF(p, 0xf8df); HALF(p + 2, 0xf000); *(uint32_t *)(p + 4) = (uint32_t)to; }     /* ldr.w pc, [pc] */
static const struct { uint32_t at; void *to; } STUBS[] = {
    { 0x0804652a, f0 }, { 0x08046548, f0 }, { 0x0804656e, f0 }, { 0x083ce0f0, fenable }, { 0x083ce0d0, fdisable }, { 0x08068a04, f0 }, { 0x080689e4, f0 }, { 0x080582c0, f0 }, { 0x08082faa, f0 }, { 0x083d5a2a, f0 },
    { 0x0841c1b4, fgc }, { 0x083c2df0, fgc }, { 0x08483436, fen }, { 0x084835a8, fdis }, { 0x084822dc, fvp }, { 0x08481d90, f0 }, { 0x08482574, f0 }, { 0x08480d64, f0 }, { 0x08480eb6, f0 }, { 0x0848141e, f0 }, { 0x08076da8, f0 },
    { 0x084817cc, fbind }, { 0x0848146c, fimg }, { 0x08484b24, f0 }, { 0x084808ac, f0 }, { 0x083ec870, fgc }, { 0x083fe878, f0 }, { 0x083fe7f8, fqueue }, { 0x0842b194, f0 }, { 0x08427a60, f0 }, { 0x0842b1a0, f0 }, { 0x084268f0, f0 },
    { 0x084137a8, fopen_ }, { 0x08423be0, f0 }, { 0x08417e18, f1 }, { 0x0841cddc, fread_ }, { 0x0841ba42, fwrite_ }, { 0x0841b09e, ftrunc_ }, { 0x0840718c, f0 }, { 0x0841bb7c, fexists }, { 0x083fbf22, fmkdir }, { 0x08049598, fsize_ },
    { 0x0842b440, falloc }, { 0x0842d86c, f0 }, { 0x0842ae80, fgc }, { 0x084069d8, f0 },
    { 0x08480efe, f0 }, { 0x08481ffa, f0 }, { 0x0848365c, f0 }, { 0x08408ca4, f0 },
};
static hb_shared_t shared; static uint32_t fb[240 * 432], tcb[64]; typedef void (*frame_fn)(int, int, uint32_t);
static uint32_t on_stack(void *f, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t top);
asm(".arm\n.type on_stack,%function\non_stack: push {r4-r11,lr}\n mov r8,sp\n ldr r4,[sp,#36]\n ldr r5,[sp,#40]\n ldr r6,[sp,#44]\n mov r7,r0\n mov r0,r1\n mov r1,r2\n mov r2,r3\n mov r3,r4\n mov sp,r6\n push {r5,r6}\n mov r9,#0x5a\n mov r10,#0x6b\n mov r11,#0x7c\n blx r7\n cmp r9,#0x5a\n cmpeq r10,#0x6b\n cmpeq r11,#0x7c\n mov sp,r8\n movne r0,#0xdead\n pop {r4-r11,pc}\n");
#define ST_TOP 0x0b000000u
#define ST_LEN 0x10000u
extern const uint8_t app_start[], app_end[];
asm(".section .rodata\n.align 4\n.global app_start\napp_start: .incbin \"gulpcity.hbapp\"\n.global app_end\napp_end:\n.text\n");
#define TIMER (*(volatile uint32_t *)0x3c700084u)
static frame_fn launch(void)
{
    uint32_t r = on_stack((void *)((base + ((const uint32_t *)app_start)[1]) | 1u), 0, (uint32_t)fb, 240, 432, (uint32_t)&shared, ST_TOP); memset(up, 0, sizeof up); memset(shown, 0, sizeof shown); return (frame_fn)r;
}
static void frames(frame_fn f, int n, int x, int y, int down)
{
    while (n--) { frame++; TIMER += 16600; shared.touch[1] = x; shared.touch[2] = y; shared.touch[3] = down; tris = draws = 0; if (on_stack((void *)f, 240, 432, frame, 0, 0, ST_TOP) == 0xdead) bad("registers not kept", 0); if (tris > most) most = tris; if (draws > mdraws) mdraws = draws; if (tris > 1250) bad("triangles", tris); if (blend_on) bad("blending left on", 0); }
}
__attribute__((used)) static void run(void)
{
    const uint32_t *h = (const uint32_t *)app_start; const uint8_t *im = app_start + 24; const uint32_t *rel; frame_fn f; static uint32_t act[5]; uint32_t used, wasm;
    static uint8_t alt[16384]; uint32_t ss[3] = { (uint32_t)alt, 0, sizeof alt }; sys(186, (long)ss, 0, 0, 0, 0, 0);
    act[0] = (uint32_t)crash; act[1] = 0x08000004u | 0x40000000u; for (int s = 4; s <= 11; s++) if (s != 9 && s != 10) sys(174, s, (long)act, 0, 8, 0, 0);
    map(0x08000000, 0x01000000); for (uint32_t a = 0x08000000; a < 0x08900000; a += 2) HALF(a, 0xdeff);      /* anything unknown stops here */
    for (unsigned i = 0; i < sizeof STUBS / sizeof STUBS[0]; i++) stub(STUBS[i].at, STUBS[i].to);
    map(0x3c700000, 4096); map(0x0a800000, 0x100000); map(ST_TOP - ST_LEN, ST_LEN); for (uint32_t a = ST_TOP - ST_LEN; a < ST_TOP; a += 4) *(uint32_t *)a = 0xa5a5a5a5u;
    *(uint32_t *)0x0890b950 = (uint32_t)tcb; TIMER = 1234567;
    base = 0x09400010; map(0x09400000, 0x200000); memset((void *)0x09400000, 0xcc, 0x200000);
    memcpy((void *)base, im, h[2]); memset((void *)(base + h[2]), 0, h[3] - h[2]); rel = (const uint32_t *)(im + h[2]); for (uint32_t i = 0; i < h[4]; i++) *(uint32_t *)(base + rel[i]) += base;
    asm volatile("mov r7,#2\n movt r7,#15\n mov r0,%0\n mov r1,%1\n mov r2,#0\n svc 0" :: "r"(base), "r"(base + h[3]) : "r0", "r1", "r2", "r7");
    shared.magic = HB_SHARED_MAGIC; shared.version = HB_SHARED_VERSION; shared.trace = ftrace; shared.touch[0] = (int32_t)TOUCH_MAGIC;
    f = launch(); if (!f || (uint32_t)f == 0xdead) { say("  FAIL: the app refused to start "); hex((uint32_t)f); say("\n"); quit(1); }
    say("  entered; frame function at offset "); hex((uint32_t)f - base); say("\n");
    frames(f, N_TEX * 3 + 8, 0, 0, 0); if (uploads != N_TEX) bad("textures", uploads); if (!tcb[12]) bad("no floating-point context", 0); if (!made) bad("no data folder", 0);
    say("  loaded, title screen showing\n"); frames(f, 60, 0, 0, 0); frames(f, 3, 120, 327, 1); frames(f, 240, 0, 0, 0); if (wrote) bad("early write", wrote);
    for (int i = 0; i < PLAY; i++) { int k = i % 160; frames(f, 1, 120 + (k < 80 ? k - 40 : 120 - k), 300 + ((i / 90) & 1 ? 28 : -28), i % 400 > 4); }
    frames(f, 300, 0, 0, 0); wasm = wrote; if (!wasm) bad("the round was not saved", 0); say("  played a round and saved\n");
    f = launch(); if (!f) bad("relaunch", 0); frames(f, 300, 0, 0, 0); say("  opened a second time\n");
    for (used = ST_LEN; used && *(uint32_t *)(ST_TOP - used) == 0xa5a5a5a5u; used -= 4) { }
    say("  "); dec(frame); say(" frames, most "); dec(most); say(" triangles and "); dec(mdraws); say(" draws, stack used "); dec(used); say(" bytes, "); dec(errors); say(" problems\n"); say(errors ? "LAUNCH TEST FAILED\n" : "LAUNCH TEST PASSED\n"); quit(errors != 0);
}
__attribute__((naked, used)) void _start(void) { asm("bic sp,sp,#7\n b run"); }
