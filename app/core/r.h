/* r.h: the renderer. Turns models, ground and interface into the lists in gulp.h.
 *
 * Some hardware is easily upset: the iPod nano's driver restarts the iPod when a frame has
 * more triangles than it has memory for, when a triangle has next to no area, or when it has
 * to clip one itself (found by the authors of the 3D ports in this repository). So all of
 * that is settled here, for every platform:
 *   - no more than cfg.max_tris triangles leave this file in a frame
 *   - every triangle covers at least 2 square pixels and is half a pixel across
 *   - everything is clipped to just inside the view
 *   - no draw has more than 384 vertices or 768 indices */
#ifdef GC_BIG                           /* a phone: far more of the city at once */
#define MAXV      60000
#define MAXI      (3 * 21000)
#define MAXD      250
#else
#define MAXV      (384 * 13)
#define MAXI      (3 * 1400)
#define MAXD      40
#endif
#define DRAW_V    384
#define DRAW_I    768
#define INSET     0.9990234375f

static gc_vtx   rv[MAXV];
static uint16_t ri[MAXI];
static gc_draw  rd[MAXD];
static int      r_nv, r_ni, r_nd, r_tris, r_limit, r_open;
static int      r_tex, r_blend, r_depth;
static float    r_w, r_h, r_hw, r_hh, r_u, r_v;     /* r_u, r_v: texels to texture coordinates */
static int      r_lost;                             /* triangles left out for want of room (tests look at it) */

/* ---- small maths, self-contained so that every platform plays the same ---- */
#define PI 3.14159265f
static float fabs_(float a) { return a < 0 ? -a : a; }
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static int   mini(int a, int b) { return a < b ? a : b; }
static int   maxi(int a, int b) { return a > b ? a : b; }
static int   clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float root(float v) { return v > 0 ? __builtin_sqrtf(v) : 0; }
static float sine(float x)
{
    float q = x * (1.f / (2 * PI)), k; int n = (int)q;
    if (q < (float)n) n--;
    k = q - (float)n;                               /* turn, 0..1 */
    if (k > .75f) k -= 1.f; else if (k > .25f) k = .5f - k;
    k *= 2 * PI;
    { float s = k * k; return k * (1 - s * (.16666667f - s * (.00833333f - s * .000198f))); }
}
static float cosine(float x) { return sine(x + PI / 2); }
static float wave(float ms, float period) { return sine(ms * (2 * PI) / period); }
static float ease_out(float t) { t = 1 - clampf(t, 0, 1); return 1 - t * t * t; }
static float ease_back(float t) { t = clampf(t, 0, 1) - 1; return 1 + t * t * (2.7f * t + 1.7f); }

static uint32_t pack_rgb(float r, float g, float b, float a)     /* 0..1 each, out premultiplied */
{
    float k = clampf(a, 0, 1) * 255.f;
    return (uint32_t)(clampf(r, 0, 1) * k + .5f) | (uint32_t)(clampf(g, 0, 1) * k + .5f) << 8 | (uint32_t)(clampf(b, 0, 1) * k + .5f) << 16 | (uint32_t)(k + .5f) << 24;
}
static uint32_t hex(uint32_t c, float a) { return pack_rgb((float)(c >> 16 & 255) / 255.f, (float)(c >> 8 & 255) / 255.f, (float)(c & 255) / 255.f, a); }
static uint32_t mixhex(uint32_t a, uint32_t b, float t)
{
    int k = (int)(clampf(t, 0, 1) * 256), r = 0;
    for (int s = 0; s < 24; s += 8) { int x = (int)(a >> s & 255), y = (int)(b >> s & 255); r |= (x + (y - x) * k / 256) << s; }
    return (uint32_t)r;
}

/* ---- output ---- */
static void r_begin(int w, int h, int limit)
{
    r_nv = r_ni = r_nd = r_tris = r_lost = 0; r_open = 0; r_limit = mini(limit, MAXI / 3);
    r_w = (float)w; r_h = (float)h; r_hw = r_w * .5f; r_hh = r_h * .5f;
    r_u = 1.f / ATLAS_W; r_v = 1.f / ATLAS_H; r_tex = r_blend = r_depth = 0;
}
static void r_state(int tex, int blend, int depth)
{
    if (tex != r_tex || blend != r_blend || depth != r_depth) r_open = 0;
    r_tex = tex; r_blend = blend; r_depth = depth;
}
/* Room for a polygon in the current draw; starts another when it is full. */
static gc_draw *r_room(int nv, int nt)
{
    if (r_tris + nt > r_limit || r_nv + nv > MAXV) { r_lost += nt; return 0; }
    if (r_open && (rd[r_nd - 1].nv + nv > DRAW_V || rd[r_nd - 1].ni + nt * 3 > DRAW_I)) r_open = 0;
    if (!r_open) {
        gc_draw *d;
        if (r_nd == MAXD) { r_lost += nt; return 0; }
        d = &rd[r_nd++];
        d->tex = (uint8_t)r_tex; d->blend = (uint8_t)r_blend; d->depth = (uint8_t)r_depth;
        d->v0 = (uint16_t)r_nv; d->i0 = (uint16_t)r_ni; d->nv = d->ni = 0;
        r_open = 1;
    }
    return &rd[r_nd - 1];
}
static int r_push(gc_draw *d, const gc_vtx *v) { rv[r_nv] = *v; d->nv++; return r_nv++; }
static void r_index(gc_draw *d, int a, int b, int c)
{
    ri[r_ni++] = (uint16_t)a; ri[r_ni++] = (uint16_t)b; ri[r_ni++] = (uint16_t)c;
    d->ni = (uint16_t)(d->ni + 3); r_tris++;
}
/* Is a triangle, corners in pixels and twice its area given, fit to draw? */
static int r_fit(float ax, float ay, float bx, float by, float cx, float cy, float a2)
{
    float e0, e1, e2, l;
    if (!(a2 >= 4.f)) return 0;
    e0 = (bx - ax) * (bx - ax) + (by - ay) * (by - ay);
    e1 = (cx - bx) * (cx - bx) + (cy - by) * (cy - by);
    e2 = (ax - cx) * (ax - cx) + (ay - cy) * (ay - cy);
    l = maxf(e0, maxf(e1, e2));
    return a2 * a2 >= .3f * l;
}
static int r_code(const gc_vtx *v)
{
    float k = v->w * INSET;
    return (v->x < -k) | (v->x > k) << 1 | (v->y < -k) << 2 | (v->y > k) << 3 | (v->z < -k) << 4 | (v->z > k) << 5;
}
static float r_side(const gc_vtx *v, int p)
{
    float k = v->w * INSET;
    switch (p) { case 0: return v->x + k; case 1: return k - v->x; case 2: return v->y + k; case 3: return k - v->y; case 4: return v->z + k; default: return k - v->z; }
}
static uint32_t mix_rgba(uint32_t a, uint32_t b, float t)
{
    uint32_t k = (uint32_t)(t * 256.f), rb = a & 0xff00ff, ga = a >> 8 & 0xff00ff;
    rb += (((b & 0xff00ff) - rb) * k) >> 8; ga += (((b >> 8 & 0xff00ff) - ga) * k) >> 8;
    return (rb & 0xff00ff) | (ga & 0xff00ff) << 8;
}
/* A convex polygon in clip space, up to 12 corners, counter-clockwise when seen from the
 * front. Clips, drops the back side if cull is set, and fans it out. */
static void r_poly(const gc_vtx *in, int n, int cull)
{
    static gc_vtx a[20], b[20]; static float sx[20], sy[20];       /* static: the iPod calls us on a small stack */
    int all = 63, any = 0, first = -1, idx[20], nt = 0; gc_draw *d;
    const gc_vtx *p = in;
    for (int k = 0; k < n; k++) { int c = r_code(&in[k]); all &= c; any |= c; }
    if (all) return;
    if (any) {
        gc_vtx *o = a;
        for (int s = 0; s < 6; s++) {
            int m = 0;
            if (!(any >> s & 1)) continue;
            for (int k = 0; k < n; k++) {
                const gc_vtx *q = &p[k], *e = &p[(k + 1) % n]; float dq = r_side(q, s), de = r_side(e, s);
                if (dq >= 0) o[m++] = *q;
                if ((dq >= 0) != (de >= 0)) {
                    float t = dq / (dq - de); gc_vtx *z = &o[m++];
                    z->x = q->x + (e->x - q->x) * t; z->y = q->y + (e->y - q->y) * t; z->z = q->z + (e->z - q->z) * t; z->w = q->w + (e->w - q->w) * t;
                    z->u = q->u + (e->u - q->u) * t; z->v = q->v + (e->v - q->v) * t; z->rgba = q->rgba == e->rgba ? q->rgba : mix_rgba(q->rgba, e->rgba, t);
                }
            }
            n = m; p = o; o = o == a ? b : a;
            if (n < 3) return;
        }
    }
    for (int k = 0; k < n; k++) {
        float i = 1.f / p[k].w;
        sx[k] = p[k].x * i * r_hw; sy[k] = p[k].y * i * r_hh; idx[k] = -1;
        /* on the edge to within rounding counts as on it; pull it back in */
    }
    for (int k = 1; k + 1 < n; k++) {
        float a2 = (sx[k] - sx[0]) * (sy[k + 1] - sy[0]) - (sx[k + 1] - sx[0]) * (sy[k] - sy[0]);
        if (a2 < 0 && !cull) a2 = -a2;
        if (r_fit(sx[0], sy[0], sx[k], sy[k], sx[k + 1], sy[k + 1], a2)) { nt++; if (first < 0) first = k; }
    }
    if (!nt) return;
    d = r_room(n, nt);
    if (!d) return;
    for (int k = 1; k + 1 < n; k++) {
        float a2 = (sx[k] - sx[0]) * (sy[k + 1] - sy[0]) - (sx[k + 1] - sx[0]) * (sy[k] - sy[0]);
        if (a2 < 0 && !cull) a2 = -a2;
        if (!r_fit(sx[0], sy[0], sx[k], sy[k], sx[k + 1], sy[k + 1], a2)) continue;
        for (int m = 0; m < 3; m++) { int q = m ? k + m - 1 : 0; if (idx[q] < 0) idx[q] = r_push(d, &p[q]); }
        r_index(d, idx[0], idx[k], idx[k + 1]);
    }
}

/* ---- the camera: looks north and down at the ground, never turns ---- */
static struct { float x, y, z, sp, cp, fx, fy, za, zb, dist, px; float l, r, n, s; } cam;     /* px: pixels per metre at the target; l r n s: ground in view */
static void to_clip(float x, float y, float z, gc_vtx *v)
{
    float dx = x - cam.x, dy = y - cam.y, dz = z - cam.z, w = -dy * cam.sp - dz * cam.cp;
    v->x = dx * cam.fx; v->y = (dy * cam.cp - dz * cam.sp) * cam.fy; v->z = w * cam.za + cam.zb; v->w = w;
}
/* across: metres of ground across the screen at the target; lift: target's place on the screen above the middle, 0..1 */
static void camera(float tx, float tz, float across, float pitch, float lift)
{
    float fy = 3.4f, aspect = r_h / r_w, d, n, f, t;
    cam.sp = sine(pitch); cam.cp = cosine(pitch); cam.fy = fy; cam.fx = fy * aspect;
    if (aspect < 1.f) { cam.fx = fy; cam.fy = fy / aspect; }        /* a wide screen shows more sideways */
    d = across * .5f * cam.fx;
    cam.dist = d; cam.px = r_hw * cam.fx / d;
    cam.x = tx; cam.y = d * cam.sp; cam.z = tz + d * cam.cp + lift * d / (cam.fy * cam.sp);
    n = d * .3f; f = d * 2.6f;
    cam.za = (f + n) / (f - n); cam.zb = -2 * f * n / (f - n);
    /* where the corners of the view meet the ground */
    for (int k = 0; k < 2; k++) {
        float yy = k ? -1.f : 1.f, ry = yy / cam.fy * cam.cp - cam.sp, rz = -yy / cam.fy * cam.sp - cam.cp;
        t = ry < -.05f ? cam.y / -ry : f;
        t = minf(t, f);
        if (k) cam.s = cam.z + rz * t; else { cam.n = cam.z + rz * t; cam.l = cam.x - t / cam.fx; cam.r = cam.x + t / cam.fx; }
    }
}
static int to_screen(float x, float y, float z, float *sx, float *sy)
{
    gc_vtx v; to_clip(x, y, z, &v);
    if (v.w < .1f) return 0;
    *sx = r_hw + v.x / v.w * r_hw; *sy = r_hh - v.y / v.w * r_hh;
    return 1;
}

/* ---- models ---- */
typedef struct { float dir[3], amb, dif, tint[3]; } light_t;
static light_t sun;
static float  m_sx[256], m_sy[256];
static gc_vtx m_v[256];
static uint8_t m_code[256], m_have[256];
static int16_t m_slot[256];
static float  r_swing;                              /* how far the legs are out, forwards per metre down: set before each r_model */
/* rot: model to world, row by row; paint: 0xRRGGBB for the tinted faces; pit: how far down
 * the light reaches, 0 when above ground; alpha < 1 is for the blended pass. */
static void r_model(int id, const float pos[3], const float rot[9], float scale, uint32_t paint, float pit, float alpha, float glow)
{
    const model_t *m = &MODEL[id]; const mvert_t *mv = &MVERT[m->v0]; const uint8_t *t = &MTRI[m->t0 * 3];
    static float lit[N_NORMALS]; static uint16_t lit_at[N_NORMALS]; static uint16_t serial;
    float k = scale / 64.f, r[9], pc[3] = { (float)(paint >> 16 & 255) / 255.f, (float)(paint >> 8 & 255) / 255.f, (float)(paint & 255) / 255.f };
    float X = pos[0] - cam.x, Y = pos[1] - cam.y, Z = pos[2] - cam.z;
    int all = 63; gc_draw *d = 0;
    if (!++serial) { for (int i = 0; i < N_NORMALS; i++) lit_at[i] = 0; serial = 1; }
    for (int i = 0; i < 9; i++) r[i] = rot[i] * k;
    for (int i = 0; i < m->nv; i++) {
        float x = mv[i].x, y = mv[i].y, z = mv[i].z; int limb = mv[i].limb;
        if (limb && r_swing != 0) z += (limb == 1 || limb == 4 ? r_swing : -r_swing) * ((float)(limb < 3 ? m->hip : m->arm) - y);      /* each hangs from its joint; arms go against the legs */
        float wx = X + r[0] * x + r[1] * y + r[2] * z, wy = Y + r[3] * x + r[4] * y + r[5] * z, wz = Z + r[6] * x + r[7] * y + r[8] * z;
        float w = -wy * cam.sp - wz * cam.cp, iw; gc_vtx *o = &m_v[i]; int c;
        o->x = wx * cam.fx; o->y = (wy * cam.cp - wz * cam.sp) * cam.fy; o->z = w * cam.za + cam.zb; o->w = w;
        c = r_code(o); m_code[i] = (uint8_t)c; all &= c;
        if (w > .01f) { iw = 1.f / w; m_sx[i] = o->x * iw * r_hw; m_sy[i] = o->y * iw * r_hh; }
        o->u = wy + cam.y;                          /* kept for the shading, below; the real u comes with it */
        m_have[i] = 0; m_slot[i] = -1;
    }
    if (all) return;
    for (int i = 0; i < m->nt; i++, t += 3) {
        int whole = !(m_code[t[0]] | m_code[t[1]] | m_code[t[2]]);
        if (m_code[t[0]] & m_code[t[1]] & m_code[t[2]]) continue;
        if (whole) {
            float ax = m_sx[t[0]], ay = m_sy[t[0]], bx = m_sx[t[1]], by = m_sy[t[1]], cx = m_sx[t[2]], cy = m_sy[t[2]];
            if (!r_fit(ax, ay, bx, by, cx, cy, (bx - ax) * (cy - ay) - (cx - ax) * (by - ay))) continue;
        }
        for (int q = 0; q < 3; q++) {
            int i0 = t[q]; const mvert_t *a = &mv[i0]; float l, deep, cr, cg, cb; int n = a->n;
            if (m_have[i0]) continue;
            m_have[i0] = 1;
            if (lit_at[n] != serial) {
                float nx = NORMALS[n][0] * (1 / 127.f), ny = NORMALS[n][1] * (1 / 127.f), nz = NORMALS[n][2] * (1 / 127.f);
                float gx = rot[0] * nx + rot[1] * ny + rot[2] * nz, gy = rot[3] * nx + rot[4] * ny + rot[5] * nz, gz = rot[6] * nx + rot[7] * ny + rot[8] * nz;
                lit_at[n] = serial;
                lit[n] = sun.amb + .1f * gy + sun.dif * maxf(0, gx * sun.dir[0] + gy * sun.dir[1] + gz * sun.dir[2]);
            }
            l = lit[n] + glow; deep = m_v[i0].u;
            if (pit > 0 && deep < 0) l *= maxf(0, 1 + deep / pit);
            l *= 1 / 255.f;
            cr = a->r * l * sun.tint[0]; cg = a->g * l * sun.tint[1]; cb = a->b * l * sun.tint[2];
            if (a->f) { cr *= pc[0]; cg *= pc[1]; cb *= pc[2]; }
            m_v[i0].u = a->u * r_u; m_v[i0].v = a->v * r_v; m_v[i0].rgba = pack_rgb(cr, cg, cb, alpha);
        }
        if (!whole) { gc_vtx p[3] = { m_v[t[0]], m_v[t[1]], m_v[t[2]] }; int was = r_nd; r_poly(p, 3, 1); if (r_nd != was) { d = 0; } continue; }
        {
            gc_draw *e = r_room(3, 1);
            if (!e) return;
            if (e != d) { for (int q = 0; q < m->nv; q++) m_slot[q] = -1; d = e; }
            for (int q = 0; q < 3; q++) if (m_slot[t[q]] < 0) m_slot[t[q]] = (int16_t)r_push(d, &m_v[t[q]]);
            r_index(d, m_slot[t[0]], m_slot[t[1]], m_slot[t[2]]);
        }
    }
}

/* ---- flat things on the ground ---- */
static void ground_vtx(gc_vtx *v, float x, float y, float z, float u, float w, uint32_t c) { to_clip(x, y, z, v); v->u = u * r_u; v->v = w * r_v; v->rgba = c; }

/* ---- interface: pixels from the top left ---- */
static void r_quad2(float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t top, uint32_t bot)
{
    float l = x / r_hw - 1, r = (x + w) / r_hw - 1, t = 1 - y / r_hh, b = 1 - (y + h) / r_hh;
    gc_vtx p[4] = { { l, b, 0, 1, u0 * r_u, v1 * r_v, bot }, { r, b, 0, 1, u1 * r_u, v1 * r_v, bot }, { r, t, 0, 1, u1 * r_u, v0 * r_v, top }, { l, t, 0, 1, u0 * r_u, v0 * r_v, top } };
    r_poly(p, 4, 0);
}
/* any quad, turned: centre, half extents along two axes */
static void r_quad_turn(float cx, float cy, float ax, float ay, float bx, float by, const art_t *a, uint32_t c)
{
    float u0 = a->x, v0 = a->y, u1 = a->x + a->w, v1 = a->y + a->h; gc_vtx p[4]; static const signed char S[4][2] = { { -1, 1 }, { 1, 1 }, { 1, -1 }, { -1, -1 } };
    for (int k = 0; k < 4; k++) { float px = cx + ax * S[k][0] + bx * S[k][1], py = cy + ay * S[k][0] + by * S[k][1]; p[k] = (gc_vtx){ px / r_hw - 1, 1 - py / r_hh, 0, 1, (S[k][0] < 0 ? u0 : u1) * r_u, (S[k][1] < 0 ? v0 : v1) * r_v, c }; }
    r_poly(p, 4, 0);
}
