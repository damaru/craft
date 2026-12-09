#include "lower/cconst.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* cint_lit has only the writer, so the target model comes from cw_model(w).
   A writer built without a model (a unit test) still needs the host widths:
   the fallback is the same model a host target would set. */
static const LayoutModel *model_of(const Cw *w) {
    static LayoutModel host;
    static bool ready;

    if (cw_model(w) != NULL)
        return cw_model(w);
    if (!ready) {
        TargetCfg t;

        tcfg_host(&t);
        layout_model_from(&t, &host);
        ready = true;
    }
    return &host;
}

static bool is_min_mag(const CInt *ci, uint64_t mag) {
    if (!ci->is_signed || ci->bits <= 0)
        return false;
    return mag == (ci->bits >= 64 ? (UINT64_C(1) << 63)
                                  : (UINT64_C(1) << (ci->bits - 1)));
}

const char *cint_lit(Cw *w, IntKind k, uint64_t mag, bool neg) {
    const CInt *ci = cint_get(model_of(w), k);
    char b[80];
    const char *suf = "";

    if (ci == NULL)
        return arena_strndup(cw_arena(w), "0", 1);

    if (ci->is_signed) {
        /* A signed minimum is written as (-MAX - 1): the magnitude 2^(n-1)
           alone is out of range for every signed C type, and the subtraction
           is exact and well defined.  The cast around the whole value keeps
           the expression at the declared C type. */
        if (is_min_mag(ci, mag))
            snprintf(b, sizeof b, "((%s)(-%" PRIu64 " - 1))", ci->ctype, mag - 1);
        else if (neg)
            snprintf(b, sizeof b, "((%s)-%" PRIu64 ")", ci->ctype, mag);
        else
            snprintf(b, sizeof b, "((%s)%" PRIu64 ")", ci->ctype, mag);
    } else if (k == IK_CHAR) {
        /* char is uint32_t and its values always fit a plain int literal, so
           it needs neither a suffix nor an unsigned spelling. */
        snprintf(b, sizeof b, "((%s)%" PRIu64 ")", ci->ctype, mag);
    } else {
        /* A bare decimal above INT_MAX has no signed type on a 32-bit int
           target; u covers values up to UINT32_MAX and ull the 64-bit ones. */
        suf = ci->bits > 32 ? "ull" : "u";
        snprintf(b, sizeof b, "((%s)%" PRIu64 "%s)", ci->ctype, mag, suf);
    }
    return arena_strndup(cw_arena(w), b, strlen(b));
}
