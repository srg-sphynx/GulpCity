/* gulp.h: everything a platform needs to run Gulp City.
 *
 * The game is plain C with no operating system, no heap and no graphics API in it. Each
 * frame the platform fills in gc_input, calls gc_frame(), and draws the lists that come
 * back: clip-space triangles, already lit, culled and clipped, in one of five textures.
 * nano/gulpcity.c does that with OpenGL ES 1.1 in about 200 lines; an iPhone would do the
 * same with Metal, a larger triangle budget and atlases exported at a higher scale. */
#ifndef GULP_H
#define GULP_H
#include <stdint.h>

typedef struct { float x, y, z, w, u, v; uint32_t rgba; } gc_vtx;   /* rgba: r in the low byte, premultiplied */
/* _S: the same picture at half size, for when the camera is far away. Ground: one per city;
 * world: day and night. */
enum { N_CITIES = 7, TEX_GROUND = 0, TEX_GROUND_S = N_CITIES, TEX_WORLD = 2 * N_CITIES, TEX_WORLD_S = TEX_WORLD + 2, TEX_UI = TEX_WORLD + 4, TEX_ART, N_TEX };
typedef struct {
    uint8_t  tex, blend, depth;             /* depth: test, and write unless blending; blend: premultiplied over */
    uint16_t v0, nv, i0, ni;                /* indices are into the whole frame's vertices */
} gc_draw;
typedef struct {
    const gc_vtx *v; const uint16_t *i; const gc_draw *d;
    int nv, ni, nd;
    float clear[3];
} gc_list;

typedef struct {
    int w, h;                               /* pixels */
    uint32_t ms;                            /* a millisecond clock */
    int down, x, y;                         /* the finger */
    int has_tilt; float tilt_x, tilt_y, tilt_z;     /* the pull of gravity, in g: towards the right
                                             * edge, the bottom edge and the back of the screen */
} gc_input;

typedef struct {
    int max_tris;                           /* per frame, everything included */
    uint32_t seed;
    int day;                                /* days since some fixed date, 0 if unknown: picks the goals */
} gc_config;

/* save may be NULL or stale; anything unusable starts a new game. */
void gc_init(const gc_config *c, const void *save, int size);
const gc_list *gc_frame(const gc_input *in);
/* The save, if it changed since the last call, else NULL. */
const void *gc_save(int *size);
/* A number that grows with every save, 0 if this is not a good one: keep two, load the later. */
uint32_t gc_save_stamp(const void *save, int size);
/* Texture contents: w x h texels of RGB565, or RGBA4444 premultiplied when *alpha is set.
 * They never change. Good until the next call. */
const uint16_t *gc_texture(int tex, int *w, int *h, int *alpha);
void gc_pause(void);                        /* the player was called away */
#endif
