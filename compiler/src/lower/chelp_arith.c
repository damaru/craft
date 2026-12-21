#include "lower/chelp.h"

#include <stdarg.h>

#include "sema/tcfg.h"

static const char *fmt(Cw *w, const char *f, ...) {
    Arena *a = cw_arena(w);
    va_list ap, aq;
    int n;

    va_start(ap, f);
    va_copy(aq, ap);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) {
        va_end(aq);
        return "";
    }
    char *s = arena_alloc(a, (size_t)n + 1);

    vsnprintf(s, (size_t)n + 1, f, aq);
    va_end(aq);
    return s;
}

static const CInt *ci(Cw *w, IntKind k) {
    const LayoutModel *m = cw_model(w);

    if (!m) {
        static LayoutModel host;
        static bool live;

        if (!live) {
            TargetCfg cfg;

            tcfg_host(&cfg);
            layout_model_from(&cfg, &host);
            live = true;
        }
        m = &host;
    }
    return cint_get(m, k);
}

const char *chelp_wrap(Cw *w, IntKind k, char op, const char *l, const char *r) {
    const CInt *c = ci(w, k);

    (void)w;
    if (!c)
        return fmt(w, "((uint64_t)((uint64_t)(%s) %c (uint64_t)(%s)))", l, op, r);
    /* An unsigned C type of at least int rank already wraps modulo its own
       width and is never promoted, so the wide dance is redundant.  Types
       narrower than int (u8/u16/c short) still promote and keep the wide
       intermediate.  Signed types keep it because signed overflow is UB. */
    if (!c->is_signed && c->bits >= 32)
        return fmt(w, "((%s) %c (%s))", l, op, r);
    return fmt(w, "((%s)((%s)(%s) %c (%s)(%s)))", c->ctype, c->wide, l, op, c->wide, r);
}

const char *chelp_neg(Cw *w, IntKind k, const char *x) {
    const CInt *c = ci(w, k);

    (void)w;
    if (!c)
        return fmt(w, "((uint64_t)((uint64_t)0 - (uint64_t)(%s)))", x);
    if (!c->is_signed && c->bits >= 32)
        return fmt(w, "((%s)0 - (%s))", c->ctype, x);
    return fmt(w, "((%s)((%s)0 - (%s)(%s)))", c->ctype, c->wide, c->wide, x);
}

const char *chelp_not(Cw *w, IntKind k, const char *x) {
    const CInt *c = ci(w, k);

    (void)w;
    if (!c)
        return fmt(w, "((uint64_t)(~(uint64_t)(%s)))", x);
    if (!c->is_signed && c->bits >= 32)
        return fmt(w, "(~(%s))", x);
    return fmt(w, "((%s)(~(%s)(%s)))", c->ctype, c->wide, x);
}
