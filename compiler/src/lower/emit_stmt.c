#include "lower/emit.h"

#include <stdio.h>
#include <string.h>

#include "lower/chelp.h"
#include "lower/ctype.h"
#include "syntax/ast.h"

/* ISS-179: emit_expr.c's box typedef for an array type (emit.h is not edited;
   the helper is declared here and in emit_item.c). */
const char *emit_array_box(EmitCx *cx, const Type *t);
const char *emit_array_wrap_fn(EmitCx *cx, const Type *t);
const char *emit_array_store_fn(EmitCx *cx, const Type *t);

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

/* ---- ISS-194: is a local const's C variable read at run time? ---- */

/* A function-local `const` is also a compile-time name: a type may use it
   (an array length, ISS-167), and the checker then folds it, so the C text
   spells the number and nothing reads the local.  Before this scan the
   emitter wrote the declaration anyway, and `-Werror=unused-variable` --
   which the translated-test runner passes to the C compiler -- rejected
   `const N: usize = 16; var b: [N]i32;`, a program `craft build` accepts.
   The question is the emitter's own: does the C it writes ever name the
   variable?  Only a name expression (HX_LOCAL/HX_DEF) for the def is such a
   read, and a type is not part of this tree, so an extent never counts.

   The answer is a whole-function one, because one const's initialiser can
   read another (`const M: usize = N * 2;`): drop M's declaration and its
   initialiser goes with it, leaving l_N with no reader.  The dead set is
   therefore the least fixpoint of "not read by the body outside a const
   initialiser, and not read by the initialiser of a const that is still
   emitted".  A const whose initialiser is not effect-free is always emitted
   (as a declaration, or as a discarded value), so its reads always count.
   ISS-196 extends the discard to an aggregate-literal initialiser: it has no
   expression form, but a C compound literal cast to void -- `(void)((T){
   ... });` -- evaluates its elements (so their effects survive) and keeps
   nothing alive.  The set is recomputed per const statement -- a few linear
   walks of one function body, and a function has few local consts.  A
   function with more than SC_MAX_LOCAL_CONSTS of them keeps every
   declaration, which is the old behaviour. */

#define SC_MAX_LOCAL_CONSTS 64

typedef struct ConstDecl {
    const HirDef *d;
    const HirExpr *init;
} ConstDecl;

/* True when evaluating E can do nothing but read values, so dropping a dead
   declaration's initialiser loses nothing.  Reading a variable is pure
   whatever its value; a call, a borrow, an index (its bounds check traps), a
   slice, a cast (a float-to-int conversion traps) and a division, remainder
   or shift (their helpers trap) are not, and a construct this list does not
   name is treated as an effect. */
static bool no_effect(const HirExpr *e) {
    uint32_t op;

    switch (lv_expr_kind(e)) {
    case HX_INT:
    case HX_FLOAT:
    case HX_STR:
    case HX_CHAR:
    case HX_BOOL:
    case HX_NULL:
    case HX_DURATION:
        return true;
    case HX_LOCAL:
    case HX_DEF: {
        DefKind k = lv_def_kind(lv_expr_def(e));

        return k == DK_LOCAL || k == DK_PARAM;
    }
    case HK_COERCE:
        return no_effect(lv_expr_co_operand(e));
    case HX_UNARY:
        op = lv_expr_op(e);
        return (op == UN_NEG || op == UN_NOT || op == UN_BITNOT) &&
               no_effect(lv_expr_a(e));
    case HX_BINARY:
        op = lv_expr_op(e);
        if (op == BIN_DIV || op == BIN_REM || op == BIN_SHL || op == BIN_SHR)
            return false;
        return no_effect(lv_expr_a(e)) && no_effect(lv_expr_b(e));
    default:
        return false;
    }
}

/* Does E read D's C variable?  `base` ignores the initialisers of `const`
   declarations, whose reads belong to the fixpoint in const_is_dead rather
   than to the body.  The walk covers every sub-expression slot the HIR has
   -- a/b/c, list, block and the match arms, the same traversal
   sema/capture.c uses -- and a statement kind it does not know counts as a
   read, so an unfamiliar shape keeps the declaration instead of losing it. */
static bool expr_reads(const HirExpr *e, const HirDef *d, bool base);
static bool block_reads(const HirBlock *b, const HirDef *d, bool base);

static bool arm_reads(const HirArm *a, uint32_t n, const HirDef *d,
                      bool base) {
    uint32_t i;

    for (i = 0; i < n; i++)
        if (expr_reads(a[i].guard, d, base) ||
            expr_reads(a[i].body, d, base))
            return true;
    return false;
}

static bool expr_reads(const HirExpr *e, const HirDef *d, bool base) {
    const HirExpr *const *v;
    const HirArm *arms;
    uint32_t n, i, k;

    if (!e || !d)
        return false;
    k = lv_expr_kind(e);
    if ((k == HX_LOCAL || k == HX_DEF || k == HX_QUAL) && lv_expr_def(e) == d)
        return true;
    if (expr_reads(lv_expr_a(e), d, base) ||
        expr_reads(lv_expr_b(e), d, base) ||
        expr_reads(lv_expr_c(e), d, base))
        return true;
    v = lv_expr_list(e, &n);
    for (i = 0; i < n; i++)
        if (expr_reads(v[i], d, base))
            return true;
    if (block_reads(lv_expr_block(e), d, base))
        return true;
    arms = lv_expr_arms(e, &n);
    return arm_reads(arms, n, d, base);
}

static bool stmt_reads(const HirStmt *st, const HirDef *d, bool base) {
    const HirStmt *const *v;
    uint32_t n, i;

    if (!st)
        return false;
    switch (lv_stmt_kind(st)) {
    case HS_ITEM:
        /* A nested item is emitted as its own C function; a local of this
           body is not visible there. */
        return false;
    case HS_LET: {
        const HirDef *cd = lv_pat_def(lv_stmt_pat(st));

        /* A const declaration's initialiser is the fixpoint's business: it
           is emitted only when that declaration is. */
        if (base && cd != NULL && !(lv_def_flags(cd) & DF_MUTABLE))
            return false;
        return expr_reads(lv_stmt_init(st), d, base);
    }
    case HS_EXPR:
    case HS_ASSIGN:
    case HS_RETURN:
        if (expr_reads(lv_stmt_cond(st), d, base) ||
            expr_reads(lv_stmt_init(st), d, base))
            return true;
        break;
    case HS_IF:
    case HS_WHILE:
    case HS_MATCH:
    case HS_BLOCK:
    case HS_UNSAFE:
    case HS_DEFER:
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_GOTO:
    case HS_LABEL:
        if (expr_reads(lv_stmt_cond(st), d, base))
            return true;
        break;
    case HS_FOR:
        /* HS_FOR keeps its C-style init clause in the init slot as a
           statement, so it is walked as one and never as an expression. */
        if (expr_reads(lv_stmt_cond(st), d, base) ||
            stmt_reads(lv_for_init(st), d, base) ||
            stmt_reads(lv_stmt_step(st), d, base))
            return true;
        break;
    default:
        /* An unknown statement kind may hold anything; keeping the
           declaration is the only safe answer. */
        return true;
    }
    if (block_reads(lv_stmt_then(st), d, base) ||
        block_reads(lv_stmt_els(st), d, base))
        return true;
    v = lv_stmt_list(st, &n);
    for (i = 0; i < n; i++)
        if (stmt_reads(v[i], d, base))
            return true;
    return false;
}

static bool block_reads(const HirBlock *b, const HirDef *d, bool base) {
    const HirStmt *const *v;
    uint32_t n, i;

    if (!b)
        return false;
    if (expr_reads(lv_block_tail(b), d, base))
        return true;
    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++)
        if (stmt_reads(v[i], d, base))
            return true;
    return false;
}

/* Collects the `const` declarations of one function body, nested blocks
   included.  A decl that does not fit (SC_MAX_LOCAL_CONSTS) is left out, and
   a def the set does not name keeps its declaration, which is safe. */
static void gather_consts_stmt(const HirStmt *st, ConstDecl *v, uint32_t *n);

static void gather_consts_block(const HirBlock *b, ConstDecl *v, uint32_t *n) {
    const HirStmt *const *s;
    uint32_t ns, i;

    if (!b)
        return;
    s = lv_block_stmts(b, &ns);
    for (i = 0; i < ns; i++)
        gather_consts_stmt(s[i], v, n);
}

static void gather_consts_stmt(const HirStmt *st, ConstDecl *v, uint32_t *n) {
    const HirStmt *const *kids;
    uint32_t nk, i;

    if (!st)
        return;
    switch (lv_stmt_kind(st)) {
    case HS_ITEM:
        return;
    case HS_LET: {
        const HirDef *d = lv_pat_def(lv_stmt_pat(st));

        if (d != NULL && !(lv_def_flags(d) & DF_MUTABLE) &&
            lv_stmt_init(st) != NULL && *n < SC_MAX_LOCAL_CONSTS) {
            v[*n].d = d;
            v[*n].init = lv_stmt_init(st);
            (*n)++;
        }
        break;
    }
    case HS_FOR:
        gather_consts_stmt(lv_for_init(st), v, n);
        gather_consts_stmt(lv_stmt_step(st), v, n);
        break;
    default:
        break;
    }
    gather_consts_block(lv_stmt_then(st), v, n);
    gather_consts_block(lv_stmt_els(st), v, n);
    kids = lv_stmt_list(st, &nk);
    for (i = 0; i < nk; i++)
        gather_consts_stmt(kids[i], v, n);
}

/* True when the *declaration* of the local const D (in CX->fn's body) can be
   dropped: no emitted C ever reads it.  `live` tracks that declaration;
   `emitted` tracks the initialiser, which is written either as part of a
   live declaration or as a discarded value, so a const with an effectful
   initialiser is dead as a declaration and still counts as a reader. */
static bool const_is_dead(const EmitCx *cx, const HirDef *d) {
    ConstDecl v[SC_MAX_LOCAL_CONSTS];
    bool live[SC_MAX_LOCAL_CONSTS];
    bool emitted[SC_MAX_LOCAL_CONSTS];
    const HirBlock *body = cx ? lv_fn_body(cx->fn) : NULL;
    uint32_t n = 0, i, j;
    bool changed = true;

    if (body == NULL || d == NULL)
        return false;
    gather_consts_block(body, v, &n);
    if (n == 0)
        return false;
    for (i = 0; i < n; i++) {
        live[i] = false;
        emitted[i] = false;
    }
    for (i = 0; i < n; i++)
        if (block_reads(body, v[i].d, true))
            live[i] = true;
    while (changed) {
        changed = false;
        for (i = 0; i < n; i++)
            emitted[i] = live[i] || !no_effect(v[i].init);
        for (i = 0; i < n; i++) {
            if (!emitted[i])
                continue;
            for (j = 0; j < n; j++)
                if (!live[j] && expr_reads(v[i].init, v[j].d, false)) {
                    live[j] = true;
                    changed = true;
                }
        }
    }
    for (i = 0; i < n; i++)
        if (v[i].d == d)
            return !live[i];
    return false;
}

static bool emit_let(EmitCx *cx, const HirStmt *s) {
    Cw *w = cx->w;
    const HirDef *d = lv_pat_def(lv_stmt_pat(s));
    const Type *ty;
    const char *nm, *decl = NULL, *tn = NULL;
    const char *hoisted_init = NULL, *arr_box = NULL;
    const HirExpr *init = lv_stmt_init(s);
    bool arr_copy;

    if (!d)
        return stmt_unsupported(cx, s);
    if (init)
        hoisted_init = emit_hoist_value(cx, init);
    nm = emit_name(cx, d);
    ty = lv_def_type(d);
    /* ISS-179: an array local stays a raw C array, but C cannot initialise an
       array from an array expression (`int32_t b[4] = a;` and `= f();` are
       both rejected).  Any array initialiser that is not a literal brace list
       is therefore written as a declaration followed by a byte copy from the
       source array, the same helper the returned-box path uses.  A
       non-mutable binding loses its C `const` in that one shape because the
       copy writes into the object after its declaration; the language still
       rejects writes to it. */
    arr_copy = lv_ty_kind(ty) == TY_ARRAY && init != NULL &&
               hoisted_init == NULL && !is_agg_lit(lv_expr_kind(init));
    if (arr_copy) {
        arr_box = emit_array_store_fn(cx, ty);
        if (arr_box == NULL)
            return stmt_unsupported(cx, s);
    }
    /* ISS-194/ISS-196: a function-local `const` that no emitted C reads is a
       compile-time name only (typically an array length, ISS-167), so its C
       variable is dead, and gcc's and clang's -Wunused-variable -- which the
       translated-test runner turns into an error -- rejected a program
       `craft build` had already accepted.  Omit the declaration when nothing
       is lost; otherwise keep the initialiser's effects as a discarded-value
       statement.  An aggregate literal has no expression form, so it is
       discarded as a compound literal: `(void)((T){ ... });`, whose element
       expressions are still evaluated. */
    if (!(lv_def_flags(d) & DF_MUTABLE) && lv_stmt_init(s) != NULL &&
        const_is_dead(cx, d)) {
        const HirExpr *init = lv_stmt_init(s);

        if (no_effect(init))
            return true;
        if (is_agg_lit(lv_expr_kind(init))) {
            const char *cast = ctype_of(w, ty);

            if (cast != NULL) {
                ind(cx);
                cw_printf(w, CW_FUNCS, "(void)((%s)", cast);
                if (!emit_agg_init(cx, init, CW_FUNCS)) {
                    cw_printf(w, CW_FUNCS, ");\n");
                    return false;
                }
                cw_printf(w, CW_FUNCS, ");\n");
                return true;
            }
            /* The type cannot be spelled in a cast; keep the declaration
               below, which is the old behaviour and still correct. */
        } else {
            ind(cx);
            cw_printf(w, CW_FUNCS, "(void)(");
            if (hoisted_init != NULL)
                cw_printf(w, CW_FUNCS, "%s", hoisted_init);
            else if (!emit_expr(cx, init)) {
                cw_printf(w, CW_FUNCS, ";\n");
                return false;
            }
            cw_printf(w, CW_FUNCS, ");\n");
            return true;
        }
    }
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
    if (!(lv_def_flags(d) & DF_MUTABLE) && !arr_copy)
        cw_printf(w, CW_FUNCS, "const ");
    if (tn)
        cw_printf(w, CW_FUNCS, "%s %s", tn, nm);
    else
        cw_printf(w, CW_FUNCS, "%s", decl);
    if (init && !arr_copy) {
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
    /* §6.1 Q29/Q52: a declaration without an initializer is zero-initialized.
       The C declaration must carry the initializer too, or the local holds
       garbage (and uninitialized array locals read indeterminate values). */
    if (!init && !arr_copy)
        cw_printf(w, CW_FUNCS, " = {0}");
    cw_printf(w, CW_FUNCS, ";\n");
    if ((lv_def_flags(d) & DF_MUTABLE) && cx->fn != NULL &&
        !block_reads(lv_fn_body(cx->fn), d, false)) {
        ind(cx);
        cw_printf(w, CW_FUNCS, "(void)%s;\n", nm);
    }
    if (arr_copy) {
        ind(cx);
        cw_printf(w, CW_FUNCS, "%s(%s, ", arr_box, nm);
        if (!emit_expr(cx, init)) {
            cw_printf(w, CW_FUNCS, ");\n");
            return false;
        }
        cw_printf(w, CW_FUNCS, ");\n");
    }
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
        /* ISS-179: a whole-array assignment copies the array (language.md
           §4.3), and C cannot assign a raw C array (`l_b = l_a;` is
           rejected).  The box's store helper copies the bytes instead; the
           left operand is an array place (a local, a parameter's `d` member,
           a field or an element) which decays to the destination pointer. */
        if (lv_stmt_op(s) == AS_SET &&
            lv_ty_kind(lv_expr_type(lv_stmt_cond(s))) == TY_ARRAY) {
            const char *bx = emit_array_store_fn(cx, lv_expr_type(lv_stmt_cond(s)));

            if (bx == NULL)
                return false;
            cw_printf(w, CW_FUNCS, "%s(", bx);
            if (!emit_expr(cx, lv_stmt_cond(s)))
                return false;
            cw_printf(w, CW_FUNCS, ", ");
            if (!emit_expr(cx, lv_stmt_init(s)))
                return false;
            cw_printf(w, CW_FUNCS, ")");
            return true;
        }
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
            lv_ty_kind(lv_expr_type(lv_stmt_cond(s))) != TY_ARRAY &&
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
    const HirExpr *val = lv_stmt_cond(s);
    const Type *vt = val ? lv_expr_type(val) : NULL;
    bool arr = vt != NULL && lv_ty_kind(vt) == TY_ARRAY;
    const char *bx = NULL;

    /* ISS-179: the function's C result type for an array is the box struct,
       so every return path hands back the box: `return <box>_wrap(<array>);`.
       C cannot return an array, and the box's wrap helper copies the array
       into the struct the C caller receives by value. */
    if (arr) {
        bx = emit_array_wrap_fn(cx, vt);
        if (bx == NULL)
            return stmt_unsupported(cx, s);
    }
    if (val) {
        const char *hoisted = emit_hoist_value(cx, val);

        if (hoisted) {
            ind(cx);
            if (arr)
                cw_printf(w, CW_FUNCS, "return %s(%s);\n", bx, hoisted);
            else
                cw_printf(w, CW_FUNCS, "return %s;\n", hoisted);
            return true;
        }
    }
    ind(cx);
    cw_printf(w, CW_FUNCS, "return");
    if (val) {
        cw_printf(w, CW_FUNCS, " ");
        if (arr)
            cw_printf(w, CW_FUNCS, "%s(", bx);
        if (!emit_expr(cx, val)) {
            cw_printf(w, CW_FUNCS, arr ? ");\n" : ";\n");
            return false;
        }
        cw_printf(w, CW_FUNCS, arr ? ");\n" : ";\n");
        return true;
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
        {
            /* ISS-179: a discarded array-returning call lowers to
               `(f()).d;`, a member lvalue with temporary lifetime, and both C
               compilers warn -Wunused-value for it.  An explicit cast to void
               keeps a legal discarded call clean under -Werror. */
            bool discarded = e != NULL &&
                             lv_ty_kind(lv_expr_type(e)) == TY_ARRAY;

            if (discarded)
                cw_printf(cx->w, CW_FUNCS, "(void)(");
            if (!emit_expr(cx, e)) {
                cw_printf(cx->w, CW_FUNCS, discarded ? ");\n" : ";\n");
                return false;
            }
            cw_printf(cx->w, CW_FUNCS, discarded ? ");\n" : ";\n");
        }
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

            {
                const Type *tt = ret ? lv_expr_type(tail) : NULL;
                bool arr = tt != NULL && lv_ty_kind(tt) == TY_ARRAY;
                const char *bx = NULL;

                /* ISS-179: a value tail that is the function's array result
                   is wrapped into the box struct here, exactly as an explicit
                   `return e;` is. */
                if (arr) {
                    bx = emit_array_wrap_fn(cx, tt);
                    if (bx == NULL) {
                        ind(cx);
                        emit_unsupported(cx->w, tail, (int)k);
                        cw_printf(cx->w, CW_FUNCS, ";\n");
                        return false;
                    }
                }
                ind(cx);
                if (ret)
                    cw_printf(cx->w, CW_FUNCS, "return ");
                if (arr)
                    cw_printf(cx->w, CW_FUNCS, "%s(", bx);
                if (!emit_expr(cx, tail)) {
                    cw_printf(cx->w, CW_FUNCS, arr ? ");\n" : ";\n");
                    return false;
                }
                cw_printf(cx->w, CW_FUNCS, arr ? ");\n" : ";\n");
            }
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
