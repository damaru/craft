#include "lower/emit_foreign.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/cconst.h"
#include "lower/ctype.h"
#include "lower/view.h"
#include "sema/modules.h"
#include "sema/tc.h"
#include "syntax/ast.h"

static void set_err(EmitCx *cx, const char *fmt, ...) {
    va_list ap;

    if (!cx)
        return;
    va_start(ap, fmt);
    vsnprintf(cx->err, sizeof cx->err, fmt, ap);
    va_end(ap);
}

static void cputs(Cw *w, CwSec s, const char *t) {
    cw_printf(w, s, "%s", t);
}

/* Sources 1 and 2 are the compiler-provided units (the C99 table and the
   rest of the prelude); the checker declares them with no body and they are
   covered by an `#include`, so emitting a prototype would duplicate the
   declaration (Q65).  A def built from any other unit is source 3. */
static bool from_provided_unit(const HirUnit *u) {
    /* The prelude's C99 table is covered by the `#include`s its entries
       carry, so its own declarations emit no prototype.  A toolchain std
       unit with run-time definitions is compiled like a user unit and its
       own `extern "C"` declarations (std/error's errno shim) need their C
       prototypes here (ISS-692). */
    if (lv_unit_has_runtime_defs(u))
        return false;
    return unit_is_compiler_provided(u) || unit_in_std_dir(u);
}

static bool foreign_decl(const HirDef *d) {
    DefKind k;

    if (!d)
        return false;
    /* Q65: a declaration translated from a `cinclude`d header is supplied by
       the `#include` the emitter writes; the header, not the compiler, is its
       one C declaration, so no prototype is emitted for it (a user header's
       translated declarations sit in the unit scope just like the C99
       table's, and emitting a prototype crashed on their unbuilt signature
       or duplicated the header's declaration; ISS-664). */
    if (lv_def_flags(d) & DF_CINCLUDE)
        return false;
    k = lv_def_kind(d);
    if (k == DK_VAR || k == DK_CONST)
        return (lv_def_flags(d) & DF_FOREIGN) != 0;
    if (lv_fn_body(d) != NULL)
        return false;
    if (k == DK_FOREIGN_FN)
        return true;
    /* `unsafe fn f(...) -> R;` with no body is a hand-written foreign
       declaration: E116 accepts exactly this form outside a compiler unit,
       so it is source 3 and needs a prototype -- the C function it names is
       defined by the host. */
    return (lv_def_flags(d) & (DF_FOREIGN | DF_UNSAFE)) != 0;
}

static bool thread_binding_name(const char *name) {
    if (!name)
        return false;
    return strncmp(name, "sc_scope_", 9) == 0 ||
           strncmp(name, "sc_task_", 8) == 0 ||
           strncmp(name, "sc_thread_", 10) == 0 ||
           strcmp(name, "sc_checkpoint") == 0 ||
           strcmp(name, "sc_sleep_ms") == 0 ||
           strncmp(name, "sc_mutex_", 9) == 0 ||
           strncmp(name, "sc_rwlock_", 10) == 0 ||
           strncmp(name, "sc_cond_", 8) == 0 ||
           strncmp(name, "sc_atomic", 9) == 0 ||
           strncmp(name, "sc_chan_", 8) == 0 ||
           strcmp(name, "sc_select") == 0 ||
           strcmp(name, "sc_select_biased") == 0;
}

static bool emit_proto(EmitCx *cx, const HirDef *d) {
    Cw *w = cx->w;
    const Type *ft, *rt;
    const HirDef *const *ps;
    const char *ret, *name;
    uint32_t np = 0, i;

    if (lv_def_kind(d) == DK_VAR || lv_def_kind(d) == DK_CONST) {
        const Type *vt;
        const char *decl;

        if (cx->sema && !lv_def_type(d)) {
            Tc *tc = tc_for_sema(cx->sema);

            if (tc)
                (void)(lv_def_kind(d) == DK_VAR ? tc_item_var(tc, (HirDef *)d)
                                                : tc_item_const(tc, (HirDef *)d));
        }
        vt = lv_def_type(d);
        name = lv_def_text(cx->tctx, d);
        if (!name || !name[0]) {
            set_err(cx, "E600-slice: foreign data declaration has no C name");
            return false;
        }
        decl = vt ? ctype_of_decl(w, vt, name) : NULL;
        if (!decl) {
            set_err(cx, "E600-slice: cannot spell the type of foreign data declaration '%s'",
                    name);
            return false;
        }
        if (lv_def_kind(d) == DK_CONST) {
            const char *q = strncmp(decl, "const ", 6) == 0 ? "" : "const ";

            cw_printf(w, CW_FOREIGN, "extern %s%s;\n", q, decl);
        } else {
            cw_printf(w, CW_FOREIGN, "extern %s;\n", decl);
        }
        return true;
    }

    /* A declaration no call reached is not typed yet.  Signature
       elaboration is the typer's, not a new analysis (Requirement 1). */
    if (cx->sema && !lv_def_type(d)) {
        Tc *tc = tc_for_sema(cx->sema);

        if (tc)
            (void)sig_callee(tc, (HirDef *)d, d->pos);
    }
    ft = lv_def_type(d);
    rt = lv_fn_result(d);

    name = lv_def_text(cx->tctx, d);
    if (!name || !name[0]) {
        set_err(cx, "E600-slice: foreign declaration has no C name");
        return false;
    }
    if (thread_binding_name(name))
        cw_include(cx->w, "craft_thread.h", false);
    ret = rt ? ctype_of(w, rt) : "void";
    if (!ret) {
        set_err(cx, "E600-slice: cannot spell the result type of foreign declaration '%s'", name);
        return false;
    }
    ps = lv_fn_params(d, &np);
    cw_printf(w, CW_FOREIGN, "%s %s(", ret, name);
    for (i = 0; i < np; i++) {
        const char *pt = ctype_of(w, lv_def_type(ps[i]));

        if (!pt) {
            set_err(cx, "E600-slice: cannot spell parameter %u of foreign declaration '%s'",
                    (unsigned)i + 1, name);
            return false;
        }
        cw_printf(w, CW_FOREIGN, "%s%s", i ? ", " : "", pt);
    }
    if (ft && lv_ty_kind(ft) == TY_FN && (ft->aux & FN_VARIADIC))
        cw_printf(w, CW_FOREIGN, "%s...", np ? ", " : "");
    else if (np == 0)
        cputs(w, CW_FOREIGN, "void");
    cputs(w, CW_FOREIGN, ");\n");
    return true;
}

bool emit_foreign_protos(EmitCx *cx, const HirUnit *u) {
    uint32_t n = 0, i;

    if (!cx || !cx->w || !u)
        return false;
    /* The unit scope holds every top-level declaration, including the
       members of an `extern "C" { ... }` block, which are not unit items:
       the block itself is the item.  Declaration order is source order. */
    n = u->scope ? u->scope->n : 0;
    for (i = 0; i < n; i++) {
        const HirDef *d = u->scope->v[i];

        if (!foreign_decl(d))
            continue;
        if (from_provided_unit(lv_def_unit(d)))
            continue;
        if (!emit_proto(cx, d))
            return false;
    }
    return true;
}

/* ---- include scan ---- */

typedef struct Uses { bool str, trap; } Uses;

static void scan_type(const Type *t, Uses *u) {
    uint32_t n, i;

    if (!t)
        return;
    switch (lv_ty_kind(t)) {
    case TY_STR:
        u->str = true;
        break;
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC:
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY:
        scan_type(lv_ty_elem(t), u);
        break;
    case TY_TUPLE:
        n = lv_ty_tuple_n(t);
        for (i = 0; i < n; i++)
            scan_type(lv_ty_tuple_at(t, i), u);
        break;
    case TY_FN:
        n = lv_ty_fn_nparams(t);
        for (i = 0; i < n; i++)
            scan_type(lv_ty_fn_param(t, i), u);
        scan_type(lv_ty_fn_result(t), u);
        break;
    case TY_ADT: case TY_DYN: {
        const Type *const *args = lv_ty_args(t, &n);

        for (i = 0; i < n; i++)
            scan_type(args[i], u);
        break;
    }
    default:
        break;
    }
}

static bool int_prim(const Type *t) {
    if (lv_ty_kind(t) != TY_PRIM)
        return false;
    switch (lv_ty_prim(t)) {
    case P_I8: case P_I16: case P_I32: case P_I64:
    case P_U8: case P_U16: case P_U32: case P_U64:
    case P_ISIZE: case P_USIZE: case P_CHAR: case P_BOOL:
    case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
    case P_C_SHORT: case P_C_USHORT: case P_C_INT: case P_C_UINT:
    case P_C_LONG: case P_C_ULONG: case P_C_LLONG: case P_C_ULLONG:
    case P_C_SSIZE:
        return true;
    default:
        return false;
    }
}

static bool float_prim(const Type *t) {
    return lv_ty_kind(t) == TY_PRIM &&
           (lv_ty_prim(t) == P_F32 || lv_ty_prim(t) == P_F64);
}

static void scan_block(const HirBlock *b, Uses *u);

static void scan_expr(const HirExpr *e, Uses *u) {
    const HirExpr *const *v;
    const HirArm *arms;
    uint32_t n = 0, i;

    if (!e)
        return;
    switch (lv_expr_kind(e)) {
    case HX_BINARY:
        switch (lv_expr_op(e)) {
        case BIN_DIV: case BIN_REM: case BIN_SHL: case BIN_SHR:
            u->trap = true;
            break;
        default:
            break;
        }
        break;
    case HX_CAST:
        if (int_prim(lv_expr_type(e)) && float_prim(lv_expr_type(lv_expr_a(e))))
            u->trap = true;
        break;
    case HX_MATCH:
        arms = lv_expr_arms(e, &n);
        for (i = 0; i < n; i++) {
            scan_expr(arms[i].guard, u);
            scan_expr(arms[i].body, u);
        }
        break;
    default:
        break;
    }
    scan_type(lv_expr_type(e), u);
    scan_expr(lv_expr_a(e), u);
    scan_expr(lv_expr_b(e), u);
    scan_expr(lv_expr_c(e), u);
    v = lv_expr_list(e, &n);
    for (i = 0; i < n; i++)
        scan_expr(v[i], u);
}

static void scan_stmt(const HirStmt *st, Uses *u) {
    const HirStmt *const *kids;
    uint32_t n = 0, i;

    if (!st)
        return;
    switch (lv_stmt_kind(st)) {
    case HS_MATCH: {
        const HirArm *arms;
        uint32_t na = 0;

        scan_expr(lv_stmt_cond(st), u);
        arms = lv_expr_arms(lv_stmt_cond(st), &na);
        for (i = 0; i < na; i++) {
            scan_expr(arms[i].guard, u);
            scan_expr(arms[i].body, u);
        }
        return;
    }
    case HS_FOR: {
        const HirStmt *init = lv_for_init(st);

        scan_stmt(init, u);
        scan_stmt(lv_stmt_step(st), u);
        scan_expr(lv_stmt_cond(st), u);
        scan_block(lv_stmt_body(st), u);
        return;
    }
    default:
        break;
    }
    if (lv_stmt_kind(st) == HS_LET || lv_stmt_kind(st) == HS_ASSIGN)
        scan_type(lv_def_type(lv_stmt_def(st)), u);
    {
        const HirDef *pd = lv_pat_def(lv_stmt_pat(st));

        scan_type(lv_def_type(pd), u);
    }
    scan_expr(lv_stmt_cond(st), u);
    scan_expr(lv_stmt_init(st), u);
    scan_block(lv_stmt_then(st), u);
    scan_block(lv_stmt_els(st), u);
    kids = lv_stmt_list(st, &n);
    for (i = 0; i < n; i++)
        scan_stmt(kids[i], u);
}

static void scan_block(const HirBlock *b, Uses *u) {
    const HirStmt *const *v;
    uint32_t n = 0, i;

    if (!b)
        return;
    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++)
        scan_stmt(v[i], u);
    scan_expr(lv_block_tail(b), u);
}

static void scan_fn(const HirDef *d, Uses *u) {
    scan_type(lv_def_type(d), u);
    scan_type(lv_fn_result(d), u);
    scan_block(lv_fn_body(d), u);
}

bool emit_foreign_includes(EmitCx *cx, const HirUnit *u) {
    Uses uses = { false, false };
    const HirDef *const *items;
    uint32_t n = 0, i;

    if (!cx || !cx->w || !u)
        return false;
    items = lv_unit_items(u, &n);
    for (i = 0; i < n; i++) {
        if (items[i] && lv_fn_body(items[i]))
            scan_fn(items[i], &uses);
        else
            scan_type(lv_def_type(items[i]), &uses);
    }
    if (uses.str)
        cw_include(cx->w, "craft_str.h", false);
    if (uses.trap)
        cw_include(cx->w, "craft_trap.h", false);
    return true;
}

/* ---- variadic argument promotion ---- */

/* C's default argument promotions for the variadic part: every integer
   narrower than `int` promotes to `int`, `f32` to `double`; `char`
   (uint32_t), the fixed-width 32/64-bit integers and pointers stay as they
   are.  This table is the single source: the real call path in emit_expr.c
   uses it directly, so a promotion change cannot drift between paths.  NULL
   means no cast. */
const char *emit_variadic_promotion(const Type *t) {
    if (lv_ty_kind(t) != TY_PRIM)
        return NULL;
    switch (lv_ty_prim(t)) {
    case P_I8: case P_I16: case P_U8: case P_U16: case P_BOOL:
    case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
    case P_C_SHORT: case P_C_USHORT:
        return "int";
    case P_F32:
        return "double";
    default:
        return NULL;
    }
}
