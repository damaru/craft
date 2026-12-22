#ifndef SC_LOWER_CCONST_H
#define SC_LOWER_CCONST_H

#include "base.h"
#include "base/arena.h"
#include "base/srcmap.h"
#include "lower/cint.h"
#include "lower/cwriter.h"

const char *cint_lit(Cw *w, IntKind k, uint64_t mag, bool neg);          /* 42u8 -> ((uint8_t)42), minimum spelled (-MAX-1) */
const char *cfloat_lit(Cw *w, double v, bool is_f32);                    /* %a, INFINITY, -INFINITY, NAN */
/* A C string literal for exactly these bytes: printable bytes as-is, \" and \\
   escaped, other bytes as \xHH with adjacent-string splitting when the next
   byte is a hex digit, and \? against trigraphs. The emitter appends its own
   NUL when it needs a terminated array; no NUL is invented here. (lower review:
   the earlier comment described a {0x68, 0x69} initialiser body, which is not
   what this function produces nor what the emitter needs.) */
const char *cstr_bytes(Cw *w, const uint8_t *p, size_t n);

#endif
