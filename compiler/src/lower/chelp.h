#ifndef SC_LOWER_CHELP_H
#define SC_LOWER_CHELP_H

#include "base.h"
#include "base/arena.h"
#include "base/srcmap.h"
#include "lower/cint.h"
#include "lower/cwriter.h"

/* chelp: expressions and on-demand static inline helpers */
const char *chelp_wrap(Cw *w, IntKind k, char op, const char *l, const char *r);   /* inline expr for + - * */
const char *chelp_neg(Cw *w, IntKind k, const char *x);
const char *chelp_not(Cw *w, IntKind k, const char *x);
const char *chelp_div(Cw *w, IntKind k, bool rem);        /* helper name; (a, b, file, line, col) */
const char *chelp_shift(Cw *w, IntKind val, IntKind cnt, bool left);
const char *chelp_cast_int(Cw *w, IntKind from, IntKind to);              /* NULL when a plain C cast is exact */
const char *chelp_f2i(Cw *w, IntKind to, bool from_f32);
const char *chelp_index(Cw *w, IntKind idx);              /* returns size_t, traps with sc_trap_bounds */
const char *chelp_vec_index(Cw *w, IntKind idx);          /* checks [i, i+k) within len, returns i */

#endif
