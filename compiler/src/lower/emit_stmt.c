#include "lower/emit.h"

#include <stdio.h>
#include <string.h>

#include "lower/ctype.h"
#include "syntax/ast.h"

/* n04b: statements and blocks.  Output goes to CW_FUNCS; indentation is two
   spaces per cx->indent level.  Control flow, match and loops are n12/n13 and
   report through emit_unsupported. */

static void ind(EmitCx *cx) {
    cw_printf(cx->w, CW_FUNCS, "%*s", cx->indent * 2, "");
}

static const char *assign_op(unsigned op) {
    switch (op) {
    case AS_SET: return "=";
    case AS_ADD: return "+=";
    case AS_SUB: return "-=";
    case AS_MUL: return "*=";
    case AS_DIV: return "/=";
    case AS_REM: return "%=";
    case AS_AND: return "&=";
    case AS_OR: return "|=";
    case AS_XOR: return "^=";
    case AS_SHL: return "<<=";
    case AS_SHR: return ">>=";
    default: return NULL;
    }
}

static bool emit_stmts(EmitCx *cx, const HirBlock *b) {
    const HirStmt *const *v;
    uint32_t n;
    bool ok = true;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++)
        if (!emit_stmt(cx, v[i]))
            ok = false;
    return ok;
}

static bool stmt_unsupported(EmitCx *cx, const HirStmt *s) {
    ind(cx);
    emit_unsupported(cx->w, lv_stmt_cond(s), (int)lv_stmt_kind(s));
    cw_printf(cx->w, CW_FUNCS, ";\n");
    return false;
}

static bool is_agg_lit(uint32_t k) {
    return k == HX_ARRAY || k == HX_TUPLE;
}


/* Value-position `if`/`match` (language.md §7.7, §8.4): C has no expression
   form for a block, so hoist into a temp declared here and filled by the
   branch emitters, then let the caller use the temp's name.  Returns NULL for
   any other expression, so callers keep their existing path. */
const char *emit_hoist_value(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *v;
    uint32_t k;
    char nm[32];
    char *keep;
    const Type *ty;
    const char *decl = NULL, *tn = NULL;

    if (!cx || !e)
        return NULL;
    v = e;
    k = lv_expr_kind(v);
    if (k != HX_IF && k != HX_MATCH)
        return NULL;
    ty = lv_expr_type(v);
    snprintf(nm, sizeof nm, "t_%u", cx->ntemp++);
    if (lv_ty_kind(ty) == TY_TUPLE)
        tn = ctype_tuple_typedef(w, ty);
    else
        decl = ctype_of_decl(w, ty, nm);
    if (!tn && !decl)
        return NULL;

    ind(cx);
    cw_printf(w, CW_FUNCS, "%s", tn ? tn : decl);
    if (tn)
        cw_printf(w, CW_FUNCS, " %s", nm);
    cw_printf(w, CW_FUNCS, ";\n");
    if (!(k == HX_IF ? emit_if(cx, v, nm) : emit_match(cx, v, nm)))
        return NULL;

    keep = arena_alloc(cx->arena, strlen(nm) + 1);
    memcpy(keep, nm, strlen(nm) + 1);
    return keep;
}

static bool emit_let(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const HirDef *d = lv_pat_def(lv_stmt_pat(s));
    const Type *ty;
    const char *nm, *decl = NULL, *tn = NULL;
    const char *hoisted_init = NULL;

    if (!d)
        return stmt_unsupported(cx, s);
    if (lv_stmt_init(s))
        hoisted_init = emit_hoist_value(cx, lv_stmt_init(s));
    nm = emit_name(cx, d);
    ty = lv_def_type(d);
    if (lv_ty_kind(ty) == TY_TUPLE) {
        /* A tuple local and its literal must share one C type; two anonymous
           `struct { ... }` spellings would not be compatible, so both use
           ctype.c's named tuple typedef (see emit_index_expr.c). */
        tn = ctype_tuple_typedef(w, ty);
    } else {
        decl = ctype_of_decl(w, ty, nm);
    }
    if (!tn && !decl)
        return stmt_unsupported(cx, s);

    ind(cx);
    if (!(lv_def_flags(d) & DF_MUTABLE))
        cw_printf(w, CW_FUNCS, "const ");
    if (tn)
        cw_printf(w, CW_FUNCS, "%s %s", tn, nm);
    else
        cw_printf(w, CW_FUNCS, "%s", decl);
    if (lv_stmt_init(s)) {
        const HirExpr *init = lv_stmt_init(s);

        cw_printf(w, CW_FUNCS, " = ");
        if (hoisted_init) {
            cw_printf(w, CW_FUNCS, "%s", hoisted_init);
        } else if (is_agg_lit(lv_expr_kind(init))) {
            if (!emit_agg_init(cx, init, CW_FUNCS)) {
                cw_printf(w, CW_FUNCS, ";\n");
                return false;
            }
        } else if (!emit_expr(cx, init)) {
            cw_printf(w, CW_FUNCS, ";\n");
            return false;
        }
    }
    cw_printf(w, CW_FUNCS, ";\n");
    return true;
}

/* The step clause of a C-style for: its statement text without indentation or
   the terminating semicolon, so the caller can place it in `for (...; ...)`.
   A step that needs a hoisted temporary cannot be expressed there and fails,
   which keeps the caller on the E600-slice path rather than miscompiling. */
bool emit_step(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const char *op;

    if (!s)
        return true;
    switch (lv_stmt_kind(s)) {
    case HS_EXPR: {
        const HirExpr *e = lv_stmt_cond(s);

        /* A macro that returns `stmt` expands to a block in statement
           position (`print(x);` -> `{ const v = ...; ... }`). Emitting it as
           an expression gave `unsupported construct (node kind 30)` because
           HX_BLOCK only had expression emitters inside `if`/`match`; here the
           block's statements are the statement, so emit them directly. */
        if (e && lv_expr_kind(e) == HX_BLOCK)
            return emit_block(cx, lv_expr_block(e));
        return emit_expr(cx, e);
    }
    case HS_ASSIGN:
        op = assign_op(lv_stmt_op(s));
        if (!op)
            return false;
        if (!emit_expr(cx, lv_stmt_cond(s)))
            return false;
        cw_printf(w, CW_FUNCS, " %s ", op);
        return emit_expr(cx, lv_stmt_init(s));
    default:
        return false;
    }
}

static bool emit_assign(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const char *op = assign_op(lv_stmt_op(s));

    if (!op)
        return stmt_unsupported(cx, s);
    {
        /* `z = if c { a } else { b };`  The right-hand side is a value form
           with no C expression spelling, so it is hoisted into a temp before
           the assignment.  Only for a side-effect-free place on the left
           (Q81 requires the place subexpressions to be evaluated first, and a
           local name is not evaluated at all). */
        uint32_t k = lv_expr_kind(lv_stmt_cond(s));
        const char *hoisted = NULL;

        if (op[0] == '=' && op[1] == 0 &&
            (k == HX_LOCAL || k == HX_DEF || k == HX_QUAL))
            hoisted = emit_hoist_value(cx, lv_stmt_init(s));
        if (hoisted) {
            ind(cx);
            if (!emit_expr(cx, lv_stmt_cond(s))) {
                cw_printf(w, CW_FUNCS, ";\n");
                return false;
            }
            cw_printf(w, CW_FUNCS, " = %s;\n", hoisted);
            return true;
        }
    }
    ind(cx);
    if (!emit_step(cx, s)) {
        cw_printf(w, CW_FUNCS, ";\n");
        return false;
    }
    cw_printf(w, CW_FUNCS, ";\n");
    return true;
}

static bool emit_return(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;

    if (lv_stmt_cond(s)) {
        const char *hoisted = emit_hoist_value(cx, lv_stmt_cond(s));

        if (hoisted) {
            ind(cx);
            cw_printf(w, CW_FUNCS, "return %s;\n", hoisted);
            return true;
        }
    }
    ind(cx);
    cw_printf(w, CW_FUNCS, "return");
    if (lv_stmt_cond(s)) {
        cw_printf(w, CW_FUNCS, " ");
        if (!emit_expr(cx, lv_stmt_cond(s))) {
            cw_printf(w, CW_FUNCS, ";\n");
            return false;
        }
    }
    cw_printf(w, CW_FUNCS, ";\n");
    return true;
}

/* Hoists any effectful range bound in this statement's expressions before
   the statement itself is written, so each bound runs once and in source
   order.  emit_hoist_bounds resets its table per call. */
static bool hoist_stmt_bounds(EmitCx *cx, const HirStmt *s) {
    if (!emit_hoist_bounds(cx, lv_stmt_init(s)))
        return false;
    if (!emit_hoist_bounds(cx, lv_stmt_cond(s)))
        return false;
    return true;
}

bool emit_stmt(EmitCx *cx, const HirStmt *s) {
    if (!s)
        return true;
    switch (lv_stmt_kind(s)) {
    case HS_EXPR:
    case HS_LET:
    case HS_ASSIGN:
    case HS_RETURN:
        if (!hoist_stmt_bounds(cx, s))
            return stmt_unsupported(cx, s);
        break;
    default:
        break;
    }
    switch (lv_stmt_kind(s)) {
    case HS_EXPR: {
        const HirExpr *e = lv_stmt_cond(s);

        /* A `-> stmt` macro expands to a block in statement position; the
           block's statements are the statement, and HX_BLOCK has no C
           expression spelling here. */
        if (e && lv_expr_kind(e) == HX_BLOCK)
            return emit_block(cx, lv_expr_block(e));
        ind(cx);
        if (!emit_expr(cx, e)) {
            cw_printf(cx->w, CW_FUNCS, ";\n");
            return false;
        }
        cw_printf(cx->w, CW_FUNCS, ";\n");
        return true;
    }
    case HS_LET:
        return emit_let(cx, s);
    case HS_ASSIGN:
        return emit_assign(cx, s);
    case HS_RETURN:
        return emit_return(cx, s);
    case HS_BLOCK: {
        bool ok;

        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "{\n");
        cx->indent++;
        ok = emit_block(cx, lv_stmt_then(s));
        cx->indent--;
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "}\n");
        return ok;
    }
    case HS_IF:
    case HS_WHILE:
    case HS_FOR:
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_LABEL:
        return emit_flow_stmt(cx, s);
    case HS_MATCH:
        return emit_match(cx, lv_stmt_cond(s), NULL);
    default:
        return stmt_unsupported(cx, s);
    }
}

bool emit_block(EmitCx *cx, const HirBlock *b) {
    const HirExpr *tail;
    bool ok;

    if (!b)
        return true;
    ok = emit_stmts(cx, b);
    tail = lv_block_tail(b);
    if (tail) {
        uint32_t k = lv_expr_kind(tail);

        if (k == HX_MATCH) {
            ok = emit_match(cx, tail, NULL) && ok;
        } else if (k == HX_BLOCK) {
            /* A block used as a block tail is a nested statement block: the
               expansion of a `-> stmt` macro ends this way (`{ ...; unsafe {
               print_i32(v); } }`), and it has no C expression spelling. */
            ok = emit_block(cx, lv_expr_block(tail)) && ok;
        } else {
            ind(cx);
            if (!emit_expr(cx, tail)) {
                cw_printf(cx->w, CW_FUNCS, ";\n");
                return false;
            }
            cw_printf(cx->w, CW_FUNCS, ";\n");
        }
    }
    return ok;
}

bool emit_block_value(EmitCx *cx, const HirBlock *b, const char *target) {
    const HirExpr *tail = b ? lv_block_tail(b) : NULL;
    bool ok;

    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "{\n");
    cx->indent++;
    ok = emit_stmts(cx, b);
    if (tail) {
        if (lv_expr_kind(tail) == HX_MATCH) {
            ok = emit_match(cx, tail, target) && ok;
        } else {
            ind(cx);
            cw_printf(cx->w, CW_FUNCS, "%s = ", target);
            if (!emit_expr(cx, tail)) {
                cw_printf(cx->w, CW_FUNCS, ";\n");
                ok = false;
            } else {
                cw_printf(cx->w, CW_FUNCS, ";\n");
            }
        }
    } else {
        ind(cx);
        cw_printf(cx->w, CW_FUNCS, "/* block value has no tail */\n");
        ok = false;
    }
    cx->indent--;
    ind(cx);
    cw_printf(cx->w, CW_FUNCS, "}\n");
    return ok;
}
