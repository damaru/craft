#include "lower/emit.h"

#include "lower/ctype.h"

/* n12: `if`/`else`, `while`, both `for` shapes, `break`/`continue` with
   labels, and labelled statements.  Everything here is a statement: a value
   block goes through emit_block_value, so the assignment happens exactly
   once per branch. */

static void ind(EmitCx *cx) {
    cw_printf(cx->w, CW_FUNCS, "%*s", cx->indent * 2, "");
}

static bool unsupported(EmitCx *cx, const HirStmt *s) {
    ind(cx);
    emit_unsupported(cx->w, lv_stmt_cond(s), (int)lv_stmt_kind(s));
    cw_printf(cx->w, CW_FUNCS, ";\n");
    return false;
}

static bool block_stmt(EmitCx *cx, const HirBlock *b) {
    bool ok;

    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "{\n");
    cx->indent++;
    ok = emit_block(cx, b);
    cx->indent--;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "}\n");
    return ok;
}

/* ---- if ---- */

static bool emit_if_chain(EmitCx *cx, const HirExpr *e, const char *target,
                          bool lead);

/* `else if` is a one-statement block holding HS_IF (hir_build_stmt.c wraps
   the nested statement), so it must not be emitted as an extra `{ ... }`. */
static const HirStmt *else_if(const HirBlock *b) {
    const HirStmt *const *v;
    uint32_t n;

    if (!b || lv_block_tail(b))
        return NULL;
    v = lv_block_stmts(b, &n);
    if (n != 1 || !v[0] || lv_stmt_kind(v[0]) != HS_IF)
        return NULL;
    return v[0];
}

static bool emit_if_blocks(EmitCx *cx, const HirExpr *cond,
                           const HirBlock *then, const HirBlock *els,
                           bool lead) {
    bool ok = true;

    if (lead)
        ind(cx);
    cw_printf(cx->w, CW_FUNCS, "if (");
    ok = emit_expr(cx, cond) && ok;
    cw_printf(cx->w, CW_FUNCS, ")\n");
    ok = block_stmt(cx, then) && ok;

    if (els) {
        const HirStmt *nested = else_if(els);

        if (nested) {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "else ");
            ok = emit_if_blocks(cx, lv_stmt_cond(nested),
                                lv_stmt_then(nested), lv_stmt_els(nested),
                                false) && ok;
        } else {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "else\n");
            ok = block_stmt(cx, els) && ok;
        }
    }
    return ok;
}

static bool emit_if_stmt(EmitCx *cx, const HirStmt *s) {
    return emit_if_blocks(cx, lv_stmt_cond(s), lv_stmt_then(s),
                          lv_stmt_els(s), true);
}

/* HX_IF in expression form: branch b/c are HX_BLOCK (or a nested HX_IF in an
   `else if`).  A non-block branch is still accepted as `target = expr;` or an
   expression statement, which keeps an unusual form diagnosed rather than
   dropped. */
static bool emit_if_expr_branch(EmitCx *cx, const HirExpr *b,
                                const char *target) {
    uint32_t k;

    if (!b)
        return false;
    k = lv_expr_kind(b);
    if (k == HX_IF)
        return emit_if_chain(cx, b, target, false);
    if (k == HX_BLOCK) {
        const HirBlock *blk = lv_expr_block(b);

        if (target)
            return emit_block_value(cx, blk, target);
        return block_stmt(cx, blk);
    }
    if (target) {
        bool ok;

        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "{\n");
        cx->indent++;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "%s = ", target);
        ok = emit_expr(cx, b);
        cw_printf(cx->w, CW_FUNCS, ";\n");
        cx->indent--;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "}\n");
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

static bool emit_if_chain(EmitCx *cx, const HirExpr *e, const char *target,
                          bool lead) {
    const HirExpr *els;
    bool ok;

    if (!cx || !e || lv_expr_kind(e) != HX_IF) {
        if (cx)
            emit_unsupported(cx->w, e, e ? (int)lv_expr_kind(e) : -1);
        return false;
    }

    if (lead)
        ind(cx);
    cw_printf(cx->w, CW_FUNCS, "if (");
    ok = emit_expr(cx, lv_expr_a(e));
    cw_printf(cx->w, CW_FUNCS, ")\n");
    ok = emit_if_expr_branch(cx, lv_expr_b(e), target) && ok;

    els = lv_expr_c(e);
    if (els) {
        ind(cx);
        if (lv_expr_kind(els) == HX_IF) {
            cw_printf(cx->w, CW_FUNCS, "else ");
            ok = emit_if_chain(cx, els, target, false) && ok;
        } else {
            cw_printf(cx->w, CW_FUNCS, "else\n");
            ok = emit_if_expr_branch(cx, els, target) && ok;
        }
    } else if (target) {
        /* A value if without else cannot assign target on the false path.
           The checker rejects it; emit a trap so the C still has a value. */
        cw_printf(cx->w, CW_FUNCS, "else\n");
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "{\n");
        cx->indent++;
        ind(cx);
        emit_unsupported(cx->w, e, (int)lv_expr_kind(e));
        cw_printf(cx->w, CW_FUNCS, ";\n");
        cx->indent--;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "}\n");
        ok = false;
    }
    return ok;
}

bool emit_if(EmitCx *cx, const HirExpr *e, const char *target) {
    return emit_if_chain(cx, e, target, true);
}
/* ---- loops ---- */

/* Emits a loop body and, for a labelled loop, the `goto` target of a labelled
   `continue`.  The target sits at the end of the body: reaching it falls off
   the body, so a `while` re-tests and a `for` runs its step and condition.
   That is exactly the C meaning of `continue`, and it works from any nesting
   depth because the label leaves the inner loops. */
static bool block_stmt_cont(EmitCx *cx, const HirBlock *b, const char *cont) {
    bool ok;

    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "{\n");
    cx->indent++;
    ok = emit_block(cx, b);
    if (cont) {
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "l_%s_cont: ;\n", cont);
    }
    cx->indent--;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "}\n");
    return ok;
}

static bool emit_while(EmitCx *cx, const HirStmt *s, const char *cont) {
    bool ok;

    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "while (");
    ok = emit_expr(cx, lv_stmt_cond(s));
    cw_printf(cx->w, CW_FUNCS, ")\n");
    return block_stmt_cont(cx, lv_stmt_then(s), cont) && ok;
}

/* A C-style `for (init; cond; step)`: the init is emitted before the loop and
   the step stays in the C for-clause.  A `continue` therefore runs the step,
   which is the whole reason the step cannot be appended to the body. */
static bool emit_for_c(EmitCx *cx, const HirStmt *s, const char *cont) {
    const HirStmt *init = lv_for_init(s);
    const HirStmt *step = lv_stmt_step(s);
    const HirExpr *cond = lv_stmt_cond(s);
    bool ok = true;

    if (init)
        ok = emit_stmt(cx, init) && ok;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "for (; ");
    if (cond)
        ok = emit_expr(cx, cond) && ok;
    else {
        /* ISS-195: `for (;;)` is spelled with a `true` condition, so the same
           header the bool literal asks for is needed here. */
        cw_include(cx->w, "stdbool.h", true);
        cw_printf(cx->w, CW_FUNCS, "true");
    }
    cw_printf(cx->w, CW_FUNCS, "; ");
    if (step)
        ok = emit_step(cx, step) && ok;
    cw_printf(cx->w, CW_FUNCS, ")\n");
    return block_stmt_cont(cx, lv_stmt_then(s), cont) && ok;
}

/* `for x in lo..hi`: HIR keeps the range as HX_OTHER with the two bounds in
   a/b and the binder def in .def.  Map it to a half-open C loop
   `for (T x = lo; x < hi; x++)`, or the inclusive form when the source wrote
   `..=` (lv_expr_range_inclusive reads NF_INCL off the retained AST node).

   LE-H6: two things forced this shape.  Each bound is now hoisted into a
   local before the loop, so it is evaluated once, in source order, and a
   mutation or a call inside `hi` cannot change the trip count of a loop that
   is already running (the language evaluates a for-in's iterable once; see
   §8.5's "e is evaluated once" for the iterator form, and Q81 for the
   left-to-right order without which `lo` and `hi` would swap places here).
   The inclusive form used to be `for (T x = lo; x <= hi; x++)`, where the
   step overflows at `T::MAX` -- signed overflow is undefined, so the C
   compiler may assume it never happens and drop the exit, and the wrapped
   value keeps `x <= hi` true for a plain build as well.  An inclusive loop
   therefore keeps the state update in the C for's third clause, where both
   `continue` and a labelled `goto l_cont` reach it, and stops updating `x`
   once it holds the last value:

       bool t_2 = (lo <= hi);            -- the range is not empty
       for (T x = lo; ; t_2 = (x < hi), x += t_2 ? 1 : 0) {
           if (!t_2) break;              -- an empty range runs no body
           <body>
       }

   `x += 1` only runs while `x < hi <= T::MAX`, so no step ever overflows, for
   a signed, an unsigned and a `c_char` element alike.  The step has to live
   in the third clause rather than at the end of the body: C's `continue`
   jumps to the third clause, so a break at the end of the body would be
   skipped by `continue` and the loop would never advance. */
static bool for_in_bound(EmitCx *cx, const HirExpr *e, char *nm, size_t n,
                         const char **decl) {
    const Type *t = lv_expr_type(e);

    snprintf(nm, n, "t_%u", cx->ntemp++);
    *decl = ctype_of_decl(cx->w, t, nm);
    return *decl != NULL;
}

static bool emit_for_in(EmitCx *cx, const HirStmt *s, const char *cont) {
    const HirDef *def = lv_stmt_def(s);
    const HirExpr *range = lv_stmt_cond(s);
    const HirExpr *lo, *hi;
    const char *nm, *decl, *lo_decl, *hi_decl;
    char lo_nm[32], hi_nm[32];
    bool incl, ok = true;

    if (!def || !range)
        return unsupported(cx, s);
    lo = lv_expr_a(range);
    hi = lv_expr_b(range);
    if (!lo || !hi)
        return unsupported(cx, s);
    nm = emit_name(cx, def);
    decl = ctype_of_decl(cx->w, lv_def_type(def), nm);
    if (!decl)
        return unsupported(cx, s);
    if (!for_in_bound(cx, lo, lo_nm, sizeof lo_nm, &lo_decl) ||
        !for_in_bound(cx, hi, hi_nm, sizeof hi_nm, &hi_decl))
        return unsupported(cx, s);
    incl = lv_expr_range_inclusive(range);

    /* The bounds, then the loop, are one statement block so the hoisted
       locals cannot leak past the loop. */
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "{\n");
    cx->indent++;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "%s = ", lo_decl);
    ok = emit_expr(cx, lo) && ok;
    cw_printf(cx->w, CW_FUNCS, ";\n");
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "%s = ", hi_decl);
    ok = emit_expr(cx, hi) && ok;
    cw_printf(cx->w, CW_FUNCS, ";\n");

    if (!incl) {
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "for (%s = %s; %s < %s; %s++)\n", decl,
                  lo_nm, nm, hi_nm, nm);
        ok = block_stmt_cont(cx, lv_stmt_then(s), cont) && ok;
    } else {
        char more[32];

        snprintf(more, sizeof more, "t_%u", cx->ntemp++);
        cw_include(cx->w, "stdbool.h", true);
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "bool %s = (%s <= %s);\n", more, lo_nm,
                  hi_nm);
        ind(cx);
        cw_printf(cx->w,
                  CW_FUNCS,
                  "for (%s = %s; ; %s = (%s < %s), %s += %s ? 1 : 0)\n", decl,
                  lo_nm, more, nm, hi_nm, nm, more);
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "{\n");
        cx->indent++;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "if (!%s)\n", more);
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "%*sbreak;\n", 4, "");
        ok = block_stmt_cont(cx, lv_stmt_then(s), cont) && ok;
        cx->indent--;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "}\n");
    }
    cx->indent--;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "}\n");
    return ok;
}

static bool emit_loop(EmitCx *cx, const HirStmt *s, const char *cont) {
    switch (lv_stmt_kind(s)) {
    case HS_WHILE:
        return emit_while(cx, s, cont);
    case HS_FOR:
        return lv_stmt_def(s) ? emit_for_in(cx, s, cont)
                              : emit_for_c(cx, s, cont);
    default:
        return unsupported(cx, s);
    }
}

/* ---- jumps and labels ---- */

/* A labelled break becomes `goto l_<name>;`; that label is placed after the
   loop by HS_LABEL, so it leaves any nesting depth.  A labelled continue
   becomes `goto l_<name>_cont;`, the label block_stmt_cont puts at the end of
   that loop's body.  An unlabelled jump keeps the C keyword. */
static bool emit_jump(EmitCx *cx, const HirStmt *s) {
    const HirDef *lab = lv_stmt_def(s);
    bool is_break = lv_stmt_kind(s) == HS_BREAK;
    const char *nm;

    if (!lab) {
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "%s;\n", is_break ? "break" : "continue");
        return true;
    }
    nm = lv_def_text(cx->tc ? cx->tc->tctx : NULL, lab);
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "goto l_%s%s;\n", nm,
              is_break ? "" : "_cont");
    return true;
}

/* `outer: <stmt>` -- emit the labelled statement, then the break label.  A
   labelled loop also gets its continue label inside the body, so a labelled
   `continue` has a real target. */
static bool emit_label(EmitCx *cx, const HirStmt *s) {
    const HirDef *lab = lv_stmt_label(s);
    const HirBlock *b = lv_stmt_then(s);
    const HirStmt *const *v = NULL;
    uint32_t n = 0;
    const char *nm;
    bool ok;

    if (!lab)
        return unsupported(cx, s);
    nm = lv_def_text(cx->tc ? cx->tc->tctx : NULL, lab);
    if (b)
        v = lv_block_stmts(b, &n);
    if (v && n == 1 && !lv_block_tail(b) &&
        (lv_stmt_kind(v[0]) == HS_WHILE || lv_stmt_kind(v[0]) == HS_FOR))
        ok = emit_loop(cx, v[0], nm);
    else
        ok = emit_block(cx, b);
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "l_%s: ;\n", nm);
    return ok;
}

bool emit_flow_stmt(EmitCx *cx, const HirStmt *s) {
    if (!cx || !s)
        return true;
    switch (lv_stmt_kind(s)) {
    case HS_IF:
        return emit_if_stmt(cx, s);
    case HS_WHILE:
    case HS_FOR:
        return emit_loop(cx, s, NULL);
    case HS_BREAK:
    case HS_CONTINUE:
        return emit_jump(cx, s);
    case HS_LABEL:
        return emit_label(cx, s);
    default:
        return unsupported(cx, s);
    }
}
