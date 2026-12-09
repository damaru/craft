#include "lower/cconst.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* %a is the exact hexadecimal form: a binary64 value always round-trips
   through it with strtod.  An f32 value is an exact float promoted to double,
   so the same digits plus an f suffix round back to the same float.
   The specials use the <math.h> macros of spec 4.1 Q161; both parse back in
   strtod (INFINITY, -INFINITY, NAN). */
const char *cfloat_lit(Cw *w, double v, bool is_f32) {
    char b[64];

    if (isnan(v)) {
        strcpy(b, "NAN");
    } else if (isinf(v)) {
        strcpy(b, signbit(v) ? "-INFINITY" : "INFINITY");
    } else {
        int n = snprintf(b, sizeof b, "%a", v);

        if (is_f32 && n > 0 && (size_t)n + 1 < sizeof b)
            strcpy(b + n, "f");
    }
    return arena_strndup(cw_arena(w), b, strlen(b));
}
