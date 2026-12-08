#ifndef SC_BASE_VEC_H
#define SC_BASE_VEC_H

#include <stdlib.h>

#include "base.h"

/* Header-only growable array.  A zero-initialised VEC(T) is empty and
 * valid; growth doubles through xrealloc.
 *
 * Every macro evaluates its vector argument more than once, so the argument
 * must be free of side effects: vec_push(&a[i++], x) is wrong. */

#define VEC(T) struct { T *v; size_t n, cap; }

static inline void *vec_grow_(void *v, size_t *cap, size_t need, size_t esz) {
    size_t c = *cap ? *cap : 8;
    while (c < need)
        c *= 2;
    if (c != *cap) {
        v = xrealloc(v, c * esz);
        *cap = c;
    }
    return v;
}

#define vec_reserve(vp, k) \
    ((vp)->v = vec_grow_((vp)->v, &(vp)->cap, (vp)->n + (k), sizeof *(vp)->v))
#define vec_push(vp, x) do { vec_reserve(vp, 1); (vp)->v[(vp)->n++] = (x); } while (0)
#define vec_pop(vp)     ((vp)->v[--(vp)->n])
#define vec_last(vp)    ((vp)->v[(vp)->n - 1])
#define vec_clear(vp)   ((vp)->n = 0)
#define vec_free(vp) do { free((vp)->v); (vp)->v = NULL; (vp)->n = (vp)->cap = 0; } while (0)

#endif
