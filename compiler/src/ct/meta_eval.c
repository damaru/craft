#include "meta_eval.h"

#include <string.h>

#include "ct_int.h"
#include "sema/sema.h"
#include "strbuf.h"
#include "token_int.h"

/* meta.eval(t: token) -> expr (ISS-218).
 *
 * The token must be an expression (PC_EXPR) or a bare token run (category 0,
 * parsed here as PC_EXPR with splices off).  The expression is built at the
 * *definition site* of the enclosing `comptime fn` -- its defining unit's
 * item scope, never the call site and never the macro's own local frame
 * (L-meta-12) -- and interpreted in the enclosing CtCtx, so fuel and frame
 * depth are shared with the macro that called it.
 *
 * A caller-supplied token (one bound from a macro argument, with no
 * definition site of its own) is refused with E605 (L-meta-13): resolving
 * call-site syntax at the definition site would let a same-spelled macro item
 * capture the caller's name.  meta.parse and a macro's own quotes set a
 * definition site, so parsed and quoted syntax is accepted. */
static int bi_eval(CtCtx *cx, const CtCall *call, CtVal *out) {
    Sema *s = cx ? cx->sema : NULL;
    const CtVal *t = call && call->nargs ? call->args[0] : NULL;
    Pos at = call ? call->pos : (Pos){ 0, 0 };
    const Node *node;
    HirScope *defscope;
    HirExpr *he;
    const CtVal *v = NULL;
    uint32_t maxd;
    int cat;
    int rc;

    if (!s || !t || t->k != CV_TOKEN) {
        ct_trap(cx, 308, at, "meta.eval() needs a token argument");
        return 1;
    }
    cat = t->as.tok.cat;
    if (cat != PC_EXPR && cat != 0) {
        ct_trap(cx, 605, at, "meta.eval: expected an expression, found %s",
                ct_parse_cat_name(cat));
        return 1;
    }
    if (cx->fn && !t->as.tok.scope) {
        ct_trap(cx, 605, at,
                "meta.eval: caller-supplied syntax is not allowed "
                "(only parsed or quoted tokens)");
        return 1;
    }
    maxd = s->opts.ct_eval_depth ? s->opts.ct_eval_depth : 32;
    if (cx->eval_depth >= maxd) {
        ct_trap(cx, 616, at,
                "meta.eval nested more than %u deep (--ct-eval-depth)", maxd);
        return 1;
    }

    node = t->as.tok.node;
    if (!node || node->kind == NK_QUOTE || node->kind == NK_TOKTREE) {
        /* A bare token run (or a quote's body) is parsed as an expression
           with splices off; ct_parse_text also gives it a fresh origin whose
           definition site is the enclosing macro's unit. */
        Sb sb = { 0 };
        CtVal ptok;

        ct_tok_text(&sb, s->ast, t);
        rc = ct_parse_text(cx, sb_str(&sb), sb_len(&sb), PC_EXPR, at, &ptok);
        sb_free(&sb);
        if (rc)
            return 1;
        node = ptok.as.tok.node;
    }

    defscope = cx->fn && cx->fn->unit ? cx->fn->unit->scope : cx->scope;
    if (!defscope)
        defscope = s->prelude;
    cx->eval_depth++;
    he = ct_hir_expr_unexpanded(s, defscope, UINT32_MAX, node);
    if (!he || he->kind == HX_ERR) {
        cx->eval_depth--;
        return 1;
    }
    rc = ct_eval_expr_ct(cx, he, &v);
    cx->eval_depth--;
    if (rc)
        return 1;
    if (!v) {
        ct_trap(cx, 605, at, "meta.eval: the expression has no compile-time value");
        return 1;
    }
    *out = *v;
    return 0;
}

void ct_register_meta_eval(void) {
    (void)ct_register_intrinsic("std/meta", "eval", bi_eval);
}
