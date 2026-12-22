#include "lower/emit.h"

#include <stdarg.h>
#include <stdio.h>

#include "lower/ctype.h"
#include "lower/enum_c.h"
#include "sema/adt_host.h"

/* n13: `match` over integers, bools, chars and enums.  Lowering is a block
   with one scrutinee temporary and a goto-label chain per arm:

       T sc_mN = <scrutinee>;
       if (!(<pattern>)) goto l_mN_0;
       <bindings>
       if (!(<guard>))   goto l_mN_0;      // falls through to the next arm
       <body>; goto l_mN_merge;
       l_mN_0: ;
       ...
       l_mN_merge: ;

   The default/wildcard arm is the last resort and is never tested.  In value
   position each body goes through emit_block_value into target, and a missing
   final arm becomes sc_trap(... UNREACHABLE ...) because the checker proved
   exhaustiveness. */

static void ind(EmitCx *cx) {
    cw_printf(cx->w, CW_FUNCS, "%*s", cx->indent * 2, "");
}

static const char *s_fmt(Cw *w, const char *f, ...) {
    va_list ap, aq;
    int n;
    char *s;

    va_start(ap, f);
    va_copy(aq, ap);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) {
        va_end(aq);
        return "";
    }
    s = arena_alloc(cw_arena(w), (size_t)n + 1);
    vsnprintf(s, (size_t)n + 1, f, aq);
    va_end(aq);
    return s;
}

static const char *tag_ctype(uint32_t nv) {
    if (nv <= 256)
        return "uint8_t";
    if (nv <= 65536)
        return "uint16_t";
    return "uint32_t";
}

static bool enum_has_payload(const TyHost *h, const Type *ty, uint32_t nv) {
    for (uint32_t v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, ty, v) != 0)
            return true;
    return false;
}

/* A payloadless enum is a C enum: its variants are members spelled
   <type>_<variant>.  A payload enum is a struct with a `tag` field and a
   `payload` union whose members carry the variant names. */
static bool emit_variant_test(EmitCx *cx, const HirPat *p, const char *tmp,
                              const Type *sty) {
    const TyHost *h;
    const void *decl;
    const HirDef *vdef = lv_pat_def(p);
    const char *vn, *tagty;
    const Type *under;
    uint64_t disc = 0;
    bool has_disc;
    uint32_t nv, tag;

    if (!vdef || lv_ty_kind(sty) != TY_ADT || !cx->tc || !cx->tc->tctx)
        return false;
    decl = lv_ty_adt_decl(sty);
    h = adt_host(cx->tc->tctx);
    if (!decl || !h)
        return false;
    nv = h->nvariants(h->self, decl);
    vn = lv_def_text(cx->tc->tctx, vdef);
    has_disc = lv_def_variant_disc(vdef, &disc);
    tag = has_disc ? (uint32_t)disc : lv_def_variant_tag(vdef);
    under = enum_underlying_ty(cx->tc->tctx, h, sty);

    if (enum_has_payload(h, sty, nv)) {
        tagty = under ? ctype_of(cx->w, under) : NULL;
        if (!tagty)
            tagty = tag_ctype(nv);
        if (under != NULL) {
            const char *lit = enum_disc_lit(cx->w, under, has_disc ? disc : tag);

            if (lit == NULL)
                return false;
            cw_printf(cx->w, CW_FUNCS, "((%s).tag == %s)", tmp, lit);
        } else {
            cw_printf(cx->w, CW_FUNCS, "((%s).tag == ((%s)%u))", tmp, tagty, tag);
        }
    } else {
        const char *tn = ctype_of(cx->w, sty);

        if (!tn)
            return false;
        /* Q200 / ISS-207: a `: T` plain enum is a typedef of T' and carries
           no C enum members, so the variant test compares against the
           literal value cast to T'. */
        if (under != NULL) {
            const char *lit = enum_disc_lit(cx->w, under, has_disc ? disc : tag);

            if (lit == NULL)
                return false;
            cw_printf(cx->w, CW_FUNCS, "((%s) == %s)", tmp, lit);
        } else {
            cw_printf(cx->w, CW_FUNCS, "((%s) == (%s_%s))", tmp, tn, vn);
        }
    }
    return true;
}

static bool emit_pat_test(EmitCx *cx, const HirPat *p, const char *tmp,
                          const Type *sty) {
    const HirExpr *lit, *lit2;
    bool ok;

    switch (lv_pat_kind(p)) {
    case HP_LIT:
        lit = lv_pat_lit(p);
        if (!lit)
            return false;
        /* LE-H10: `str` is a two-word struct, so `((a) == (b))` is a C struct
           comparison — not pointer equality and not even valid C99 — while the
           language compares the bytes.  The runtime helper does that. */
        if (lv_ty_kind(sty) == TY_STR) {
            cw_include(cx->w, "craft_str.h", false);
            cw_printf(cx->w, CW_FUNCS, "sc_str_eq((%s), (", tmp);
            ok = emit_expr(cx, lit);
            cw_printf(cx->w, CW_FUNCS, "))");
            return ok;
        }
        cw_printf(cx->w, CW_FUNCS, "((%s) == (", tmp);
        ok = emit_expr(cx, lit);
        cw_printf(cx->w, CW_FUNCS, "))");
        return ok;
    case HP_RANGE:
        lit = lv_pat_lit(p);
        lit2 = lv_pat_lit2(p);
        if (!lit || !lit2)
            return false;
        cw_printf(cx->w, CW_FUNCS, "(((%s) >= (", tmp);
        ok = emit_expr(cx, lit);
        cw_printf(cx->w, CW_FUNCS, ")) && ((%s) <= (", tmp);
        ok = emit_expr(cx, lit2) && ok;
        cw_printf(cx->w, CW_FUNCS, ")))");
        return ok;
    case HP_VARIANT:
        return emit_variant_test(cx, p, tmp, sty);
    case HP_OR: {
        /* An or-pattern is a disjunction of tests over the same scrutinee
           temporary, so a C `||` chain is the whole of it.  pat_supported
           admits only alternatives that bind nothing (see pat_binds): the
           chain says *that* an alternative matched, not which one, so a
           binder could only be filled from the wrong alternative. */
        uint32_t n = lv_pat_n(p), i;

        if (n < 2)
            return false;
        cw_printf(cx->w, CW_FUNCS, "(");
        for (i = 0; i < n; i++) {
            if (i)
                cw_printf(cx->w, CW_FUNCS, " || ");
            cw_printf(cx->w, CW_FUNCS, "(");
            ok = emit_pat_test(cx, lv_pat_kid(p, i), tmp, sty);
            cw_printf(cx->w, CW_FUNCS, ")");
            if (!ok)
                return false;
        }
        cw_printf(cx->w, CW_FUNCS, ")");
        return true;
    }
    default:
        return false;
    }
}

/* Bind one declaration.  member is NULL for the whole scrutinee and the
   variant payload member name for an enum binding. */
static bool emit_bind(EmitCx *cx, const HirPat *p, const char *tmp,
                      const char *member) {
    const HirDef *d = lv_pat_def(p);
    const Type *ty = lv_pat_type(p);
    const char *nm, *decl;

    if (!d)
        return true;
    if (!ty)
        ty = lv_def_type(d);
    nm = emit_name(cx, d);
    decl = ctype_of_decl(cx->w, ty, nm);
    if (!decl)
        return false;
    ind(cx);
    if (!(lv_def_flags(d) & DF_MUTABLE))
        cw_printf(cx->w, CW_FUNCS, "const ");
    cw_printf(cx->w, CW_FUNCS, "%s = ", decl);
    if (member)
        cw_printf(cx->w, CW_FUNCS, "(%s).payload.%s", tmp, member);
    else
        cw_printf(cx->w, CW_FUNCS, "%s", tmp);
    cw_printf(cx->w, CW_FUNCS, ";\n");
    /* A payload binder may legitimately go unused in its arm; silence the
       C compiler's unused-variable warning without affecting the value. */
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "(void)%s;\n", nm);
    return true;
}

static bool emit_pat_binds(EmitCx *cx, const HirPat *p, const char *tmp) {
    const HirDef *vdef;
    const char *vn;

    switch (lv_pat_kind(p)) {
    case HP_WILD:
        return true;
    case HP_BIND:
        return emit_bind(cx, p, tmp, NULL);
    case HP_VARIANT:
        if (lv_pat_n(p) == 0)
            return true;
        if (!cx->tc || !cx->tc->tctx)
            return false;
        vdef = lv_pat_def(p);
        if (!vdef)
            return false;
        vn = lv_def_text(cx->tc->tctx, vdef);
        /* A one-field payload member is the value itself; a multi-field
           payload is a tuple struct, so each binder names .f<i>. */
        for (uint32_t i = 0; i < lv_pat_n(p); i++) {
            const HirPat *kid = lv_pat_kid(p, i);
            const char *member = vn;

            if (!kid || lv_pat_kind(kid) == HP_WILD)
                continue;
            if (lv_pat_kind(kid) != HP_BIND)
                return false;
            if (lv_pat_n(p) > 1)
                member = s_fmt(cx->w, "%s.f%u", vn, i);
            if (!emit_bind(cx, kid, tmp, member))
                return false;
        }
        return true;
    default:
        return true;
    }
}

/* Does any alternative of this pattern bind a name?  An or-pattern whose
   alternatives bind cannot be lowered as a `||` chain: the checker unifies
   the binders across alternatives (sema/pat_or.c), but the chain only yields
   a boolean, so there is no way to tell which alternative's payload the
   binder should name.  Such an arm stays on the E600-slice path instead of
   silently binding the first alternative's slot. */
static bool pat_binds(const HirPat *p) {
    if (!p)
        return false;
    if (lv_pat_kind(p) == HP_BIND)
        return true;
    for (uint32_t i = 0; i < lv_pat_n(p); i++)
        if (pat_binds(lv_pat_kid(p, i)))
            return true;
    return false;
}

static bool pat_supported(const HirPat *p) {
    if (!p)
        return true;
    switch (lv_pat_kind(p)) {
    case HP_WILD:
    case HP_BIND:
    case HP_LIT:
        return true;
    case HP_RANGE:
        return lv_pat_lit(p) != NULL && lv_pat_lit2(p) != NULL;
    case HP_VARIANT:
        for (uint32_t i = 0; i < lv_pat_n(p); i++) {
            const HirPat *kid = lv_pat_kid(p, i);

            if (kid && lv_pat_kind(kid) != HP_WILD &&
                lv_pat_kind(kid) != HP_BIND)
                return false;
        }
        return true;
    case HP_OR:
        /* Two or more alternatives, each one a supported test that binds
           nothing: `1 | 2`, `1..=5 | 10..=20`, and a payloadless variant
           set all lower to a `||` chain (emit_pat_test).  A wildcard or a
           binding alternative is left to the checker (it is irrefutable or
           duplicates an arm) and is not claimed here. */
        if (lv_pat_n(p) < 2)
            return false;
        for (uint32_t i = 0; i < lv_pat_n(p); i++) {
            const HirPat *kid = lv_pat_kid(p, i);
            uint32_t kk = lv_pat_kind(kid);

            if (!kid || kk == HP_WILD || kk == HP_BIND || pat_binds(kid) ||
                !pat_supported(kid))
                return false;
        }
        return true;
    default:
        return false;
    }
}

static bool is_default(const HirPat *p) {
    return !p || lv_pat_kind(p) == HP_WILD || lv_pat_kind(p) == HP_BIND;
}

static bool arm_body(EmitCx *cx, const HirExpr *b, const char *target) {
    if (!b)
        return false;
    if (lv_expr_kind(b) == HX_BLOCK) {
        const HirBlock *blk = lv_expr_block(b);
        bool ok;

        if (target)
            return emit_block_value(cx, blk, target);
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "{\n");
        cx->indent++;
        ok = emit_block(cx, blk);
        cx->indent--;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "}\n");
        return ok;
    }
    if (target) {
        bool ok;

        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "%s = ", target);
        ok = emit_expr(cx, b);
        cw_printf(cx->w, CW_FUNCS, ";\n");
        return ok;
    }
    ind(cx);
    if (!emit_expr(cx, b)) {
        cw_printf(cx->w, CW_FUNCS, ";\n");
        return false;
    }
    cw_printf(cx->w, CW_FUNCS, ";\n");
    return true;
}

/* The HirPatKind spelling, so a diagnostic names the construct instead of a
   bare number.  An unlisted kind still gets the number. */
static const char *pat_kind_name(uint32_t k) {
    switch (k) {
    case HP_WILD: return "wildcard";
    case HP_BIND: return "binding";
    case HP_LIT: return "literal";
    case HP_VARIANT: return "variant";
    case HP_CONST: return "const";
    case HP_TUPLE: return "tuple";
    case HP_STRUCT: return "struct";
    case HP_OR: return "or-pattern";
    case HP_RANGE: return "range";
    case HP_REF: return "ref";
    default: return NULL;
    }
}

static void match_unsupported(EmitCx *cx, const HirExpr *e, int kind,
                              const char *target) {
    ind(cx);
    if (target)
        cw_printf(cx->w, CW_FUNCS, "%s = ", target);
    emit_unsupported(cx->w, e, kind);
    cw_printf(cx->w, CW_FUNCS, ";\n");
}

/* An arm pattern the emitter does not claim.  The reason is written into
   the C as an E600-slice comment and into cx->err: on a failure the driver
   deletes the partial C, so a message pointing only at that file would point
   at nothing, and passing the pattern kind to emit_unsupported (which
   expects an expression kind) printed a name from the wrong enum. */
static void match_pat_unsupported(EmitCx *cx, const HirPat *p,
                                  const char *target) {
    const char *nm = pat_kind_name(lv_pat_kind(p));
    char msg[128];

    if (nm)
        snprintf(msg, sizeof msg,
                 "E600-slice: match arm pattern '%s' is not lowerable yet", nm);
    else
        snprintf(msg, sizeof msg,
                 "E600-slice: match arm pattern kind %u is not lowerable yet",
                 (unsigned)lv_pat_kind(p));
    ind(cx);
    if (target)
        cw_printf(cx->w, CW_FUNCS, "%s = ", target);
    cw_include(cx->w, "craft_trap.h", true);
    cw_printf(cx->w, CW_FUNCS,
              "/* %s */ (sc_trap(__FILE__, __LINE__, 0, SC_TRAP_UNREACHABLE), 0)",
              msg);
    cw_printf(cx->w, CW_FUNCS, ";\n");
    if (cx->err[0] == 0)
        snprintf(cx->err, sizeof cx->err, "%s", msg);
}

bool emit_match(EmitCx *cx, const HirExpr *e, const char *target) {
    const HirExpr *scrut;
    const Type *sty;
    const HirArm *arms;
    const char *tmp = NULL, *decl = NULL;
    uint32_t n, i, id;
    bool ok = true, have_default = false, tmp_used = false;

    if (!cx || !e || lv_expr_kind(e) != HX_MATCH) {
        if (cx)
            match_unsupported(cx, e, e ? (int)lv_expr_kind(e) : -1, target);
        return false;
    }
    if (cx->tc && cx->tc->tctx && cw_tyctx(cx->w) == NULL)
        ctype_bind(cx->w, cx->tc->tctx, cw_unit_path(cx->w));

    scrut = lv_expr_a(e);
    sty = lv_expr_type(scrut);
    arms = lv_expr_arms(e, &n);
    if (!scrut || lv_ty_kind(sty) == TY_ERR) {
        match_unsupported(cx, e, (int)lv_expr_kind(e), target);
        return false;
    }
    for (i = 0; i < n; i++) {
        if (!pat_supported(arms[i].pat)) {
            match_pat_unsupported(cx, arms[i].pat, target);
            return false;
        }
        if (is_default(arms[i].pat))
            have_default = true;
        /* ISS-196: the scrutinee temporary is read only by a pattern test
           (every non-default pattern) or by a binding arm's declaration
           (`emit_bind` copies the temporary into the binder).  A match whose
           arms are all plain wildcards -- the common `match x { _ => ... }`
           -- never names it, and gcc/clang -Werror=unused-variable rejected
           the emitted C. */
        if (!is_default(arms[i].pat) ||
            lv_pat_kind(arms[i].pat) == HP_BIND)
            tmp_used = true;
    }

    id = cx->ntemp++;
    if (tmp_used) {
        tmp = s_fmt(cx->w, "sc_m%u", id);
        decl = ctype_of_decl(cx->w, sty, tmp);
        if (!decl) {
            match_unsupported(cx, e, (int)lv_expr_kind(e), target);
            return false;
        }
    }

    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "{\n");
    cx->indent++;
    if (tmp_used) {
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "%s = ", decl);
        ok = emit_expr(cx, scrut) && ok;
        cw_printf(cx->w, CW_FUNCS, ";\n");
    } else {
        /* Nobody reads the temporary, but the scrutinee's own effects must
           still happen: `(void)(...)` evaluates it and silences
           -Wunused-value.  A `_` arm beside others still reads the temporary
           through the tested arm, and a `_` arm with a guard keeps working
           because the guard is emitted below. */
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "(void)(");
        ok = emit_expr(cx, scrut) && ok;
        cw_printf(cx->w, CW_FUNCS, ");\n");
    }

    for (i = 0; i < n; i++) {
        const HirArm *a = &arms[i];
        const char *next = s_fmt(cx->w, "l_m%u_%u", id, i);
        /* Only a failed test or guard jumps to the next-arm label.  A
           trailing `_` arm has neither, and an emitted label nothing jumps
           to is an unused label: -Wall says so and a -Werror C compile (the
           runner's compile mode) then fails a correct program. */
        bool tested = !is_default(a->pat) || a->guard != NULL;

        if (!is_default(a->pat)) {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "if (!(");
            ok = emit_pat_test(cx, a->pat, tmp, sty) && ok;
            cw_printf(cx->w, CW_FUNCS, ")) goto %s;\n", next);
        }
        ok = emit_pat_binds(cx, a->pat, tmp) && ok;
        if (a->guard) {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "if (!(");
            ok = emit_expr(cx, a->guard) && ok;
            cw_printf(cx->w, CW_FUNCS, ")) goto %s;\n", next);
        }
        ok = arm_body(cx, a->body, target) && ok;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "goto l_m%u_merge;\n", id);
        if (tested) {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "%s: ;\n", next);
        }
    }

    /* Emit the exhaustiveness trap even when the match is not in a value
       position: a statement match with no default must not fall through, and
       a noreturn call here also tells the C compiler that a function whose
       body ends in an exhaustive match does not run off the end. */
    if (!have_default) {
        cw_include(cx->w, "craft_trap.h", true);
        ind(cx);
        cw_printf(cx->w,
                  CW_FUNCS,
                  "sc_trap(__FILE__, __LINE__, 0, SC_TRAP_UNREACHABLE);\n");
    }
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "l_m%u_merge: ;\n", id);
    cx->indent--;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "}\n");
    return ok;
}
