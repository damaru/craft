#include "lower/emit.h"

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

static bool emit_let(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const HirDef *d = lv_pat_def(lv_stmt_pat(s));
    const Type *ty;
    const char *nm, *decl = NULL, *tn = NULL;

    if (!d)
        return stmt_unsupported(cx, s);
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
        if (is_agg_lit(lv_expr_kind(init))) {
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

static bool emit_assign(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const char *op = assign_op(lv_stmt_op(s));

    if (!op)
        return stmt_unsupported(cx, s);
    ind(cx);
    if (!emit_expr(cx, lv_stmt_cond(s))) {
        cw_printf(w, CW_FUNCS, ";\n");
        return false;
    }
    cw_printf(w, CW_FUNCS, " %s ", op);
    if (!emit_expr(cx, lv_stmt_init(s))) {
        cw_printf(w, CW_FUNCS, ";\n");
        return false;
    }
    cw_printf(w, CW_FUNCS, ";\n");
    return true;
}

static bool emit_return(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;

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

bool emit_stmt(EmitCx *cx, const HirStmt *s) {
    if (!s)
        return true;
    switch (lv_stmt_kind(s)) {
    case HS_EXPR:
        ind(cx);
        if (!emit_expr(cx, lv_stmt_cond(s))) {
            cw_printf(cx->w, CW_FUNCS, ";\n");
            return false;
        }
        cw_printf(cx->w, CW_FUNCS, ";\n");
        return true;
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
        if (lv_expr_kind(tail) == HX_MATCH) {
            ok = emit_match(cx, tail, NULL) && ok;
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
