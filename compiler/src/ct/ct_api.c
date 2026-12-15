#include "ct_int.h"

#include "expand_call.h"
#include "sema/resolve.h"

#include <string.h>

#include "sema/sema.h"

int ct_splice_source(Sema *s, const char *text, int cat, Pos at, CtVal *out) {
    (void)s;
    (void)text;
    (void)cat;
    (void)at;
    (void)out;
    return 1;                                   /* implemented with the expansion pass (d19) */
}

Sym ct_gensym(Sema *s, const char *hint) {
    static uint32_t serial;
    char buf[128];

    snprintf(buf, sizeof buf, "%s$%u", hint ? hint : "g", ++serial);
    return intern(s->in, buf, strlen(buf));
}

/* The HIR of SYNTAX with no `comptime fn` expanded on the way (see ct_int.h).  The
 * flag is global to the build pass, so the previous value is restored. */
HirExpr *ct_hir_expr_unexpanded(Sema *s, HirScope *sc, uint32_t seq, const Node *n) {
    bool prev = ct_expand_ctfn_active();
    HirExpr *e;

    ct_expand_ctfn(true);
    e = hir_expr(s, sc, seq, n);
    ct_expand_ctfn(prev);
    return e;
}
