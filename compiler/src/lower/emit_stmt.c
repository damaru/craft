#include "lower/emit.h"

#include <stdio.h>
#include <string.h>

#include "lower/chelp.h"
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
                /* emit_agg_init reports only `false`; say which initialiser
                   failed so the driver's message does not point at a partial
                   C file it deletes. */
                if (cx->err[0] == 0)
                    snprintf(cx->err, sizeof cx->err,
                             "E600-slice: the %s initialiser of '%s' is not "
                             "lowerable yet",
                             lv_expr_kind(init) == HX_ARRAY ? "array" : "tuple",
                             nm);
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

/* The IntKind of a primitive type.  emit_expr.c and emit_index_expr.c carry
   the same small table; ctype.h has no entry point for it and this batch does
   not edit headers, so the copy stays local with the others. */
static IntKind ik_of(const Type *t) {
    if (lv_ty_kind(t) != TY_PRIM)
        return IK_COUNT;
    switch (lv_ty_prim(t)) {
    case P_I8: return IK_I8;
    case P_I16: return IK_I16;
    case P_I32: return IK_I32;
    case P_I64: return IK_I64;
    case P_U8: return IK_U8;
    case P_U16: return IK_U16;
    case P_U32: return IK_U32;
    case P_U64: return IK_U64;
    case P_ISIZE: return IK_ISIZE;
    case P_USIZE: return IK_USIZE;
    case P_C_CHAR: return IK_C_CHAR;
    case P_C_SCHAR: return IK_C_SCHAR;
    case P_C_UCHAR: return IK_C_UCHAR;
    case P_C_SHORT: return IK_C_SHORT;
    case P_C_USHORT: return IK_C_USHORT;
    case P_C_INT: return IK_C_INT;
    case P_C_UINT: return IK_C_UINT;
    case P_C_LONG: return IK_C_LONG;
    case P_C_ULONG: return IK_C_ULONG;
    case P_C_LLONG: return IK_C_LLONG;
    case P_C_ULLONG: return IK_C_ULLONG;
    case P_C_SSIZE: return IK_C_SSIZE;
    case P_CHAR: return IK_CHAR;
    default: return IK_COUNT;
    }
}

/* LE-C3: the checked form of a compound assignment.

   `x op= y` cannot keep the C compound operator.  language.md §4.1 makes
   integer arithmetic wrap modulo 2^n (§8.5: `MIN / -1` and an out-of-range
   shift count trap instead), and the binary spelling `x = x op y` lowers to a
   chelp_* operation that produces that result through unsigned C99
   arithmetic.  A raw `x += y` hands the C compiler a signed overflow
   (undefined, so it may be assumed away) and a raw `/=` or `<<=` a raw
   signed division or shift -- for the commonest arithmetic form in the
   language, while `a = a + b` was already checked.  The compound operator is
   rewritten here to the same checked operation.

   The one thing compound assignment does differently is evaluate its place
   once (Q81, §7.1: "the place p and its keys are evaluated once, then e,
   then the read-modify-write").  A naive rewrite to `x = x op y` would
   evaluate a place such as `a[f()]` twice, so the place is passed by
   address -- `&(<place>)` is evaluated exactly once -- and a generated
   helper does the read-modify-write:

       static inline void sc_H6addasg...(<T> *p, <R> b, const char *file, ...)
       { *p = ((<T>)((<W>)(*p) + (<W>)(b))); }

   A call is an expression, so the shape also fits a C-style for step, where
   no declaration can be emitted (see emit_step's contract).  The helper's
   body comes from chelp_wrap/chelp_div/chelp_shift, so the compound and
   binary spellings emit the same arithmetic.

   Returns NULL when the plain C operator is already correct: AS_SET, the
   bitwise operators (defined by C99 6.5.10-13 in terms of the representation,
   never undefined), a float place (C float + - * is exactly IEEE), and any
   type chelp cannot spell. */

static const char *assign_word(unsigned op, char *ch) {
    switch (op) {
    case AS_ADD: *ch = '+'; return "addasg";
    case AS_SUB: *ch = '-'; return "subasg";
    case AS_MUL: *ch = '*'; return "mulasg";
    case AS_DIV: return "divasg";
    case AS_REM: return "remasg";
    case AS_SHL: return "shlasg";
    case AS_SHR: return "shrasg";
    default: return NULL;
    }
}

/* The mangled primitive name of an IntKind, for mg_arg_prim. */
static const char *assign_ik_name(IntKind k) {
    switch (k) {
    case IK_I8: return "i8";
    case IK_I16: return "i16";
    case IK_I32: return "i32";
    case IK_I64: return "i64";
    case IK_U8: return "u8";
    case IK_U16: return "u16";
    case IK_U32: return "u32";
    case IK_U64: return "u64";
    case IK_USIZE: return "usize";
    case IK_ISIZE: return "isize";
    case IK_CHAR: return "char";
    case IK_C_CHAR: return "c_char";
    case IK_C_SCHAR: return "c_schar";
    case IK_C_UCHAR: return "c_uchar";
    case IK_C_SHORT: return "c_short";
    case IK_C_USHORT: return "c_ushort";
    case IK_C_INT: return "c_int";
    case IK_C_UINT: return "c_uint";
    case IK_C_LONG: return "c_long";
    case IK_C_ULONG: return "c_ulong";
    case IK_C_LLONG: return "c_longlong";
    case IK_C_ULLONG: return "c_ulonglong";
    case IK_C_SSIZE: return "c_ssize";
    default: return NULL;
    }
}

static const char *assign_helper(EmitCx *cx, unsigned op, const Type *ty,
                                 const Type *ry) {
    Cw *w;
    const char *word, *ct, *rt, *fn, *body, *name, *lk_n, *rk_n;
    char ch = 0, key[48];
    IntKind lk, rk;
    Mangler *m;

    if (!cx || !ty || !ry)
        return NULL;
    w = cx->w;
    word = assign_word(op, &ch);
    if (!word)
        return NULL;
    if (lv_ty_kind(ty) != TY_PRIM || lv_ty_kind(ry) != TY_PRIM)
        return NULL;
    lk = ik_of(ty);
    rk = ik_of(ry);
    if (lk == IK_COUNT || rk == IK_COUNT)
        return NULL;
    lk_n = assign_ik_name(lk);
    rk_n = assign_ik_name(rk);
    if (!lk_n || !rk_n)
        return NULL;
    ct = ctype_of(w, ty);
    rt = ctype_of(w, ry);
    if (!ct || !rt)
        return NULL;

    m = mg_new(cw_arena(w));
    mg_helper(m, word);
    mg_gen_begin(m);
    mg_arg_prim(m, lk_n);
    mg_arg_prim(m, rk_n);
    mg_gen_end(m);
    name = mg_finish(m);
    snprintf(key, sizeof key, "asg:%s:%d:%d", word, (int)lk, (int)rk);
    if (!cw_once(w, key))
        return name;

    if (op == AS_ADD || op == AS_SUB || op == AS_MUL) {
        body = chelp_wrap(w, lk, ch, "(*p)", "b");
        cw_printf(w, CW_HELPERS,
                  "static inline void %s(%s *p, %s b, const char *file,\n"
                  "                      unsigned line, unsigned col)\n"
                  "{\n"
                  "    (void)file; (void)line; (void)col;\n"
                  "    *p = %s;\n"
                  "}\n\n",
                  name, ct, rt, body);
    } else {
        fn = op == AS_DIV || op == AS_REM
                 ? chelp_div(w, lk, op == AS_REM)
                 : chelp_shift(w, lk, rk, op == AS_SHL);
        if (!fn)
            return NULL;
        cw_printf(w, CW_HELPERS,
                  "static inline void %s(%s *p, %s b, const char *file,\n"
                  "                      unsigned line, unsigned col)\n"
                  "{\n"
                  "    *p = %s(*p, b, file, line, col);\n"
                  "}\n\n",
                  name, ct, rt, fn);
    }
    return name;
}

/* The step clause of a C-style for: its statement text without indentation or
   the terminating semicolon, so the caller can place it in `for (...; ...)`.
   A step that needs a hoisted temporary cannot be expressed there and fails,
   which keeps the caller on the E600-slice path rather than miscompiling. */
bool emit_step(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const char *op, *fn;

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
        /* LE-C3: the checked form, with the place taken by address so it is
           evaluated once. */
        fn = assign_helper(cx, lv_stmt_op(s), lv_expr_type(lv_stmt_cond(s)),
                           lv_expr_type(lv_stmt_init(s)));
        if (fn) {
            cw_printf(w, CW_FUNCS, "%s(&(", fn);
            if (!emit_expr(cx, lv_stmt_cond(s)))
                return false;
            cw_printf(w, CW_FUNCS, "), ");
            if (!emit_expr(cx, lv_stmt_init(s)))
                return false;
            cw_printf(w, CW_FUNCS, ", \"\", 0u, 0u)");
            return true;
        }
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
            /* ISS-191: a value tail *is* the function's result (§8.2: a
               diverging call ends a value path, so `fn f() -> i32 {
               trap("x") }` is legal), and the C statement has to carry it.
               Written as a bare expression statement the value was discarded
               (-Wunused-value) and the function fell off its non-void end.
               Only the function's own body block is a value position: the
               tail of a nested block is a statement, whose value the
               surrounding expression has already accounted for.
               HX_MATCH and HX_BLOCK keep their own handling above. */
            bool ret = cx->fn != NULL && b == lv_fn_body(cx->fn) &&
                       !(lv_ty_kind(lv_fn_result(cx->fn)) == TY_PRIM &&
                         lv_ty_prim(lv_fn_result(cx->fn)) == P_VOID);

            ind(cx);
            if (ret)
                cw_printf(cx->w, CW_FUNCS, "return ");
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
