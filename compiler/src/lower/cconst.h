#ifndef SC_LOWER_CCONST_H
#define SC_LOWER_CCONST_H

#include "base.h"
#include "base/arena.h"
#include "base/srcmap.h"
#include "lower/cint.h"
#include "lower/cwriter.h"

const char *cint_lit(Cw *w, IntKind k, uint64_t mag, bool neg);          /* 42u8 -> ((uint8_t)42), minimum spelled (-MAX-1) */
const char *cfloat_lit(Cw *w, double v, bool is_f32);                    /* %a, INFINITY, -INFINITY, NAN */
const char *cstr_bytes(Cw *w, const uint8_t *p, size_t n);               /* "{0x68, 0x69, 0}" body, NUL appended */

#endif
