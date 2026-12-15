#include "ct_int.h"

#include "expand_call.h"
#include "hyg.h"
#include "hyg_stamp.h"
#include "sema/resolve.h"
#include "srcmap.h"
#include "syntax/lexer.h"
#include "token_int.h"

#include <stdio.h>
#include <string.h>

#include "base/diag_int.h"
#include "sema/sema.h"

/* ---- meta.parse (ISS-218) -------------------------------------------------
 *
 * A parsed fragment is lexed and parsed by the same lexer and parser as
 * source text, in a synthetic virtual file, with splices off (a `$` is E103,
 * reported as E614) and `compiler_unit` off (a bodiless declaration is not an
 * intrinsic).  Failure is E614 at the call site, naming the generated line,
 * column and the parser's reason.  Success is a CV_TOKEN carrying the parsed
 * node, the category, a fresh hygiene origin and the call position.
 *
 * Hygiene: every parse call gets its own OriginId and HygEntry, whose quote
 * span is the whole synthetic text and whose definition site is the
 * enclosing `comptime fn`'s unit scope (or the call scope outside a body).
 * Every parsed node lies inside that span, so `hyg_of` returns this call's
 * stamp: names declared in parsed text are private to the expansion, binders
 * and uses in the same parse match, and free names resolve at the definition
 * site.  meta.ident remains the way to make a caller-visible name.
 */

static uint32_t parse_site_serial(Sema *s, Pos at) {
    uint32_t n = 0;

    for (uint32_t i = 0; i < s->nhyg; i++)
        if (s->hyg[i].root_pos.file == at.file && s->hyg[i].root_pos.off == at.off)
            n++;
    return n + 1;
}

static int parse_charge_nodes(CtCtx *cx, const Node *n, Pos at) {
    const Node *kids[5];
    int i;

    if (!n)
        return 0;
    if (ct_step(cx, at))
        return 1;
    kids[0] = n->a; kids[1] = n->b; kids[2] = n->c; kids[3] = n->d; kids[4] = n->e;
    for (i = 0; i < 5; i++)
        if (parse_charge_nodes(cx, kids[i], at))
            return 1;
    for (uint32_t k = 0; k < n->list.n; k++)
        if (parse_charge_nodes(cx, n->list.v[k], at))
            return 1;
    for (uint32_t k = 0; k < n->list2.n; k++)
        if (parse_charge_nodes(cx, n->list2.v[k], at))
            return 1;
    for (uint32_t k = 0; k < n->pragmas.n; k++)
        if (parse_charge_nodes(cx, n->pragmas.v[k], at))
            return 1;
    return 0;
}

/* The first error the scratch parser recorded, as a generated line/column and
 * its reason.  The scratch Diags holds lexer and parser messages; they are
 * discarded and folded into one E614 at the call site. */
static int parse_fail(CtCtx *cx, Diags *td, Pos at) {
    const Diag *first = NULL;
    LineCol lc = { 1, 1 };
    const char *msg = "invalid syntax";

    for (size_t i = 0; i < td->n; i++)
        if (td->v[i].sev == SEV_ERROR) {
            first = &td->v[i];
            break;
        }
    if (first) {
        lc = srcmap_linecol(cx->sema->map, first->at);
        msg = first->msg && first->msg[0] ? first->msg : msg;
    }
    ct_trap(cx, 614, at, "meta.parse: %s at line %u, column %u of the parsed text",
            msg, (unsigned)lc.line, (unsigned)lc.col);
    return 1;
}

int ct_parse_text(CtCtx *cx, const char *text, size_t len, int pcat, Pos at, CtVal *out) {
    Sema *s;
    char path[512];
    const char *src = "?";
    LineCol lc = { 1, 1 };
    FileId f;
    Diags *td;
    Ast *tast;
    TokVec tv;
    unsigned nerr = 0;
    ParseOpts po;
    OriginId org;
    HygId hyg;
    HirScope *defscope;
    const Node *node;

    if (!cx || !out)
        return 1;
    s = cx->sema;
    if (!text)
        len = 0;
    if (len > UINT32_MAX - 1) {
        ct_trap(cx, 614, at, "meta.parse: text is too large");
        return 1;
    }
    /* Fuel (meta.md §5.11): one step per call, one per started 64 bytes of
       text, one per parsed node. */
    if (ct_step(cx, at))
        return 1;
    for (size_t i = 0; i < len; i += 64)
        if (ct_step(cx, at))
            return 1;
    if (at.file)
        lc = srcmap_linecol(s->map, at);
    if (at.file && srcmap_path(s->map, at.file))
        src = srcmap_path(s->map, at.file);
    snprintf(path, sizeof path, "<meta.parse:%s:%u:%u#%u>", src,
             (unsigned)lc.line, (unsigned)lc.col, (unsigned)parse_site_serial(s, at));
    f = srcmap_add(s->map, path, text, len);

    td = diags_new(s->map);
    tast = ast_new(ast_arena(s->ast), ast_interner(s->ast), s->map, td);
    tv = lex_file(tast, f, &nerr);
    if (nerr || diags_count(td, SEV_ERROR) > 0) {
        int rc = parse_fail(cx, td, at);

        ast_free(tast);
        diags_free(td);
        return rc;
    }

    /* A fresh origin per call: the quote span is the whole generated text,
       the call span is the meta.parse call site.  The hygiene entry's
       definition site is the enclosing `comptime fn`'s defining unit, so
       parsed names are private and free names resolve where the macro was
       written (never at the macro's caller). */
    org = ast_origin_new(s->ast, (Span){ f, 0, (uint32_t)len },
                         (Span){ at.file, at.off, at.off }, cx->expand_org,
                         cx->fn ? cx->fn->name : 0);
    defscope = cx->fn && cx->fn->unit ? cx->fn->unit->scope : cx->scope;
    hyg = hyg_new(s, org, cx->fn, defscope, at);

    memset(&po, 0, sizeof po);
    po.splices = false;
    po.compiler_unit = false;
    node = parse_tokens(tast, tv.v, tv.n, (ParseCat)pcat, org, &po);
    if (!node || diags_count(td, SEV_ERROR) > 0) {
        int rc = parse_fail(cx, td, at);

        ast_free(tast);
        diags_free(td);
        return rc;
    }
    ast_free(tast);
    diags_free(td);
    if (parse_charge_nodes(cx, node, at)) {
        /* The fuel step already reported E600; stop without a second
           diagnostic. */
        return 1;
    }
    {
        CtVal *v = ct_tok_new(cx, node, (TokSlice){ tv.v, tv.n }, pcat, hyg, at);

        if (!v)
            return 1;
        v->as.tok.scope = defscope;
        *out = *v;
    }
    return 0;
}

/* The older public entry (ct.h).  Nothing in the compiler calls it; the
 * intrinsic entry is ct_parse_text above, which has the CtCtx the fuel
 * accounting and hygiene need.  This keeps the declaration honest. */
int ct_splice_source(Sema *s, const char *text, int cat, Pos at, CtVal *out) {
    CtCtx tmp;

    if (!s)
        return 1;
    memset(&tmp, 0, sizeof tmp);
    tmp.sema = s;
    tmp.scope = s->ct_defsite;
    tmp.budget = s->opts.fuel ? s->opts.fuel : 1000000;
    tmp.max_depth = 256;
    return ct_parse_text(&tmp, text, text ? strlen(text) : 0, cat, at, out);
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
