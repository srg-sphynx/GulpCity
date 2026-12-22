/* soft.h: draws a gc_list the way the GPU would (depth, bilinear textures, blending), and
 * checks it against the limits in core/r.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core/gulp.h"
static float *F, *Z; static int FW, FH; static uint16_t *TX[N_TEX]; static int TW[N_TEX], TH[N_TEX], TA[N_TEX];
static void soft_init(int w, int h) { FW = w; FH = h; F = malloc(sizeof(float) * 3 * w * h); Z = malloc(sizeof(float) * w * h); for (int t = 0; t < N_TEX; t++) { const uint16_t *p = gc_texture(t, &TW[t], &TH[t], &TA[t]); TX[t] = malloc(TW[t] * TH[t] * 2); memcpy(TX[t], p, TW[t] * TH[t] * 2); } }
static void texel(int t, float u, float v, float o[4])
{
    float x = u * TW[t] - .5f, y = v * TH[t] - .5f; int x0 = (int)floorf(x), y0 = (int)floorf(y); float fx = x - x0, fy = y - y0; o[0] = o[1] = o[2] = o[3] = 0;
    for (int k = 0; k < 4; k++) { int a = x0 + (k & 1), b = y0 + (k >> 1); float w = (k & 1 ? fx : 1 - fx) * (k >> 1 ? fy : 1 - fy); a = a < 0 ? 0 : a >= TW[t] ? TW[t] - 1 : a; b = b < 0 ? 0 : b >= TH[t] ? TH[t] - 1 : b; int p = TX[t][b * TW[t] + a];
        if (TA[t]) { o[0] += w * (p >> 12) / 15.f; o[1] += w * (p >> 8 & 15) / 15.f; o[2] += w * (p >> 4 & 15) / 15.f; o[3] += w * (p & 15) / 15.f; } else { o[0] += w * (p >> 11) / 31.f; o[1] += w * (p >> 5 & 63) / 63.f; o[2] += w * (p & 31) / 31.f; o[3] += w; } }
}
static void soft_draw(const gc_list *l)
{
    for (int k = 0; k < FW * FH; k++) { F[k * 3] = l->clear[0]; F[k * 3 + 1] = l->clear[1]; F[k * 3 + 2] = l->clear[2]; Z[k] = 1; }
    for (int d = 0; d < l->nd; d++) for (int i = 0; i < l->d[d].ni; i += 3) {
        const gc_vtx *v[3]; double X[3], Y[3], A; float W[3], D[3]; for (int k = 0; k < 3; k++) { v[k] = &l->v[l->i[l->d[d].i0 + i + k]]; W[k] = 1 / v[k]->w; X[k] = (v[k]->x * W[k] * .5f + .5f) * FW; Y[k] = (.5f - v[k]->y * W[k] * .5f) * FH; D[k] = v[k]->z * W[k]; }
        A = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (fabs(A) < 1e-6) continue;
        int x0 = (int)fmaxf(0, floorf(fminf(X[0], fminf(X[1], X[2])))), x1 = (int)fminf(FW - 1, ceilf(fmaxf(X[0], fmaxf(X[1], X[2])))), y0 = (int)fmaxf(0, floorf(fminf(Y[0], fminf(Y[1], Y[2])))), y1 = (int)fminf(FH - 1, ceilf(fmaxf(Y[0], fmaxf(Y[1], Y[2]))));
        int tl[3]; for (int k = 0; k < 3; k++) { int a = (k + 1) % 3, b = (k + 2) % 3; double ex = (X[b] - X[a]) * (A > 0 ? 1 : -1), ey = (Y[b] - Y[a]) * (A > 0 ? 1 : -1); tl[k] = ey < 0 || (ey == 0 && ex > 0); }
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            double px = x + .5, py = y + .5; float b[3]; int out = 0;
            for (int k = 0; k < 3; k++) { int a = (k + 1) % 3, c = (k + 2) % 3; int s = X[a] < X[c] || (X[a] == X[c] && Y[a] < Y[c]), p = s ? a : c, q = s ? c : a; double e = ((X[q] - X[p]) * (py - Y[p]) - (Y[q] - Y[p]) * (px - X[p])) / (s ? A : -A); b[k] = (float)e; if (e < 0 || (e == 0 && !tl[k])) out = 1; }
            if (out) continue;
            float z = b[0] * D[0] + b[1] * D[1] + b[2] * D[2], *f = &F[(y * FW + x) * 3]; if (l->d[d].depth && z > Z[y * FW + x]) continue;
            float w = b[0] * W[0] + b[1] * W[1] + b[2] * W[2], u = 0, vv = 0, c[4] = { 0 }, t[4];
            for (int k = 0; k < 3; k++) { float q = b[k] * W[k] / w; u += q * v[k]->u; vv += q * v[k]->v; for (int j = 0; j < 4; j++) c[j] += q * (v[k]->rgba >> (j * 8) & 255) / 255.f; }
            texel(l->d[d].tex, u, vv, t); for (int j = 0; j < 4; j++) t[j] *= c[j];
            if (l->d[d].blend) for (int j = 0; j < 3; j++) f[j] = fminf(1, t[j] + f[j] * (1 - t[3])); else { for (int j = 0; j < 3; j++) f[j] = t[j]; if (l->d[d].depth) Z[y * FW + x] = z; }
        }
    }
}
static void soft_save(const char *path)
{
    FILE *f = fopen(path, "wb"); uint8_t hd[54] = { 'B', 'M' }; *(uint32_t *)(hd + 2) = 54 + FW * FH * 4; hd[10] = 54; hd[14] = 40; *(int *)(hd + 18) = FW; *(int *)(hd + 22) = -FH; hd[26] = 1; hd[28] = 32; fwrite(hd, 54, 1, f);
    for (int k = 0; k < FW * FH; k++) { uint8_t q[4] = { (uint8_t)(F[k * 3 + 2] * 255), (uint8_t)(F[k * 3 + 1] * 255), (uint8_t)(F[k * 3] * 255), 255 }; fwrite(q, 4, 1, f); } fclose(f);
}
/* Everything the iPod's driver needs to be true. Returns 0, or says what is wrong. */
static const char *check(const gc_list *l, int w, int h, int max)
{
    static char m[160]; int tris = 0, vat = 0, iat = 0;
    for (int d = 0; d < l->nd; d++) {
        const gc_draw *q = &l->d[d]; if (!q->ni) return "empty draw"; if (q->nv > 384 || q->ni > 768) return "draw too large"; if (q->v0 != vat || q->i0 != iat) return "draws overlap"; if (q->tex >= N_TEX) return "bad texture"; vat += q->nv; iat += q->ni;
        for (int i = 0; i < q->ni; i += 3) { float X[3], Y[3], a, e = 0; tris++;
            for (int k = 0; k < 3; k++) { int n = l->i[q->i0 + i + k]; if (n < q->v0 || n >= q->v0 + q->nv) return "index outside its draw"; const gc_vtx *v = &l->v[n]; if (!(v->w > 0) || !(v->w < 1e6f)) return "bad w"; float lim = v->w * 1.00001f; if (!(fabsf(v->x) <= lim && fabsf(v->y) <= lim && fabsf(v->z) <= lim)) { snprintf(m, 160, "outside the view: %g %g %g %g tex %d", v->x, v->y, v->z, v->w, q->tex); return m; } X[k] = v->x / v->w * w * .5f; Y[k] = v->y / v->w * h * .5f; }
            a = fabsf((X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0])); for (int k = 0; k < 3; k++) { int j = (k + 1) % 3; e = fmaxf(e, (X[k] - X[j]) * (X[k] - X[j]) + (Y[k] - Y[j]) * (Y[k] - Y[j])); }
            if (a < 3.9f || a * a < .26f * e) { snprintf(m, 160, "sliver: area %g edge %g tex %d", a / 2, sqrtf(e), q->tex); return m; } }
    }
    if (vat != l->nv || iat != l->ni) return "lists do not add up"; if (tris > max) return "too many triangles"; return 0;
}
