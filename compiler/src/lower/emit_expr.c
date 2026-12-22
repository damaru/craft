#include "lower/emit.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/ct.h"
#include "ct/value.h"
#include "lower/cconst.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/ctype.h"
#include "lower/emit_foreign.h"
#include "lower/mangle.h"
#include "sema/modules.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "sema/tc.h"
#include "syntax/ast.h"

/* Expression text is built as an arena string so helpers such as chelp_wrap
   can receive both operands; only the public entry point writes to the Cw. */

static const char *s_fmt(Cw *w, const char *f, ...) {
    Arena *a = cw_arena(w);
    va_list ap, aq;
    int n;

    va_start(ap, f);
    va_copy(aq, ap);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) {
        va_end(aq);
        return "";
    }
    char *s = arena_alloc(a, (size_t)n + 1);

    vsnprintf(s, (size_t)n + 1, f, aq);
    va_end(aq);
    return s;
}

static void bind_types(Cw *w, Tc *tc) {
    if (w && tc && cw_tyctx(w) == NULL)
        ctype_bind(w, tc->tctx, cw_unit_path(w));
}

static const char *def_text(EmitCx *cx, const HirDef *d) {
    return lv_def_text(cx->tc ? cx->tc->tctx : NULL, d);
}

static const char *dup(Cw *w, const char *s) {
    return arena_strndup(cw_arena(w), s, strlen(s));
}

static const CInt *emit_cint(Cw *w, IntKind k) {
    const CInt *ci = cint_get(cw_model(w), k);

    if (ci)
        return ci;
    {
        static LayoutModel host;
        static bool live;

        if (!live) {
            TargetCfg cfg;

            tcfg_host(&cfg);
            layout_model_from(&cfg, &host);
            live = true;
        }
        return cint_get(&host, k);
    }
}

/* A non-constant operand in a binary expression may still be a negated
   integer literal.  Recognize both spellings so constant-divisor and
   constant-shift checks can avoid the checked helpers. */
static bool const_int_lit(const HirExpr *e, bool *neg, uint64_t *mag) {
    if (!e)
        return false;
    if (lv_expr_kind(e) == HX_INT) {
        *neg = false;
        *mag = lv_expr_u64(e);
        return true;
    }
    if (lv_expr_op(e) == UN_NEG) {
        const HirExpr *a = lv_expr_a(e);

        if (a && lv_expr_kind(a) == HX_INT) {
            *neg = true;
            *mag = lv_expr_u64(a);
            return true;
        }
    }
    return false;
}

const char *emit_name(EmitCx *cx, const HirDef *d) {
    Cw *w;
    Arena *a;
    DefKind k;
    Sym sym;
    const char *txt, *nm;
    uint32_t i;

    if (!d || !cx || !cx->w)
        return NULL;
    w = cx->w;
    a = cw_arena(w);
    k = lv_def_kind(d);
    sym = lv_def_name(d);
    for (i = 0; i < cx->nnames; i++)
        if (cx->nsym[i] == sym && cx->nkind[i] == (unsigned char)k &&
            (k != DK_METHOD || cx->nrecv[i] == (const void *)d))
            return cx->nname[i];

    txt = def_text(cx, d);
    if ((k == DK_FN || k == DK_METHOD) &&
        (lv_def_flags(d) & DF_EXPORT_C) != 0) {
        nm = dup(w, txt);               /* Q70: pub extern "C" keeps its name */
    } else if (k == DK_FN || k == DK_METHOD) {
        Mangler *m = mg_new(a);

        if (k == DK_METHOD) {
            const HirDef *recv = d->parent ? d->parent : d->as.fn.self_ty;
            const char *rnm = recv ? lv_def_text(cx->tc ? cx->tc->tctx : NULL, recv) : NULL;
            /* Methods use a universal (unit-independent) C name, but include
               the receiver type so two types sharing a method spelling (e.g.
               Arena.used / Scratch.used, AllocErr.message / BorrowErr.message)
               do not collide on one sc_M<name> symbol. */
            if (rnm && *rnm)
                mg_comp(m, MK_TYPE, rnm);
        } else if (cw_unit_path(w) != NULL) {
            mg_unit_path(m, cw_unit_path(w));
        }
        mg_comp(m, k == DK_METHOD ? MK_METHOD : MK_FN, txt);
        nm = dup(w, mg_finish(m));
    } else if (k == DK_FOREIGN_FN ||
               ((k == DK_VAR || k == DK_CONST) && (lv_def_flags(d) & DF_FOREIGN) != 0)) {
        nm = dup(w, txt);
    } else {
        const char *pfx;

        if (k == DK_PARAM)
            pfx = "p_";
        else if (k == DK_LOCAL)
            pfx = "l_";
        else if (k == DK_CONST || k == DK_VAR)
            pfx = "g_";
        else
            pfx = "d_";
        nm = s_fmt(w, "%s%s", pfx, txt);
    }

    /* Distinct defs can share a spelling only across scopes; a shadowing C
       name is harmless, but a parameter and local of the same spelling are
       already kept apart by p_/l_. Dedupe a genuine clash by suffix. */
    for (i = 0; i < cx->nnames; i++) {
        if (strcmp(cx->nname[i], nm) == 0) {
            unsigned n = 2;

            for (;;) {
                const char *cand = s_fmt(w, "%s_%u", nm, n++);
                uint32_t j;

                for (j = 0; j < cx->nnames; j++)
                    if (strcmp(cx->nname[j], cand) == 0)
                        break;
                if (j == cx->nnames) {
                    nm = cand;
                    break;
                }
            }
            break;
        }
    }

    if (cx->nnames == cx->capnames) {
        uint32_t cap = cx->capnames ? cx->capnames * 2 : 16;
        Sym *ns = arena_alloc(a, cap * sizeof *ns);
        unsigned char *nk = arena_alloc(a, cap * sizeof *nk);
        const char **nn = arena_alloc(a, cap * sizeof *nn);
        const void **nr = arena_alloc(a, cap * sizeof *nr);

        if (cx->nnames != 0) {
            memcpy(ns, cx->nsym, cx->nnames * sizeof *ns);
            memcpy(nk, cx->nkind, cx->nnames * sizeof *nk);
            memcpy(nn, cx->nname, cx->nnames * sizeof *nn);
            memcpy(nr, cx->nrecv, cx->nnames * sizeof *nr);
        }
        cx->nsym = ns;
        cx->nkind = nk;
        cx->nname = nn;
        cx->nrecv = nr;
        cx->capnames = cap;
    }
    cx->nsym[cx->nnames] = sym;
    cx->nkind[cx->nnames] = (unsigned char)k;
    cx->nname[cx->nnames] = nm;
    cx->nrecv[cx->nnames] = (k == DK_METHOD) ? (const void *)d : NULL;
    cx->nnames++;
    return nm;
}

/* an array-typed function result or parameter is spelled with a box
   struct, `typedef struct { T d[N]; } sc_arrw_arrN_T;`. A C function cannot
   return an array (`int32_t [16] f(void)` is a syntax error) and an array
   parameter decays to a pointer, so the box gives the array a C type that can
   be assigned, passed and returned by value. Its only member is the array
   itself, so its size, alignment and element offsets are exactly the array's:
   the layout model is untouched. Raw C arrays stay the representation of
   every array local, field, element and global, so only the boundary of a
   function converts, and only when a signature names the array type. */
static const char *box_suffix(Cw *w, const Type *t) {
    uint64_t n = 0;
    uint32_t i;
    const char *acc;

    if (t == NULL)
        return "x";
    switch (lv_ty_kind(t)) {
    case TY_PRIM:
        return prim_name(lv_ty_prim(t));
    case TY_STR:
        return "str";
    case TY_PTR:
        return s_fmt(w, "ptr_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_CONST:
        return s_fmt(w, "const_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_REF:
        return s_fmt(w, "ref_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_MUT:
        return s_fmt(w, "mut_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_OWN:
        return s_fmt(w, "own_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_GC:
        return s_fmt(w, "gc_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_ARRAY:
        if (!lv_ty_len_val(t, &n))
            n = 0;
        return s_fmt(w, "arr%" PRIu64 "_%s", n, box_suffix(w, lv_ty_elem(t)));
    case TY_SLICE:
        return s_fmt(w, "slice_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_SLICE_MUT:
        return s_fmt(w, "slicemut_%s", box_suffix(w, lv_ty_elem(t)));
    case TY_TUPLE:
        acc = s_fmt(w, "tuple%u", lv_ty_tuple_n(t));
        for (i = 0; i < lv_ty_tuple_n(t); i++)
            acc = s_fmt(w, "%s_%s", acc, box_suffix(w, lv_ty_tuple_at(t, i)));
        return acc;
    case TY_FN:
        acc = s_fmt(w, "fn%u", lv_ty_fn_nparams(t));
        for (i = 0; i < lv_ty_fn_nparams(t); i++)
            acc = s_fmt(w, "%s_%s", acc, box_suffix(w, lv_ty_fn_param(t, i)));
        return s_fmt(w, "%s_ret_%s", acc, box_suffix(w, lv_ty_fn_result(t)));
    case TY_ADT: {
        const char *tag = ctype_adt_tag(w, t);

        return tag ? tag : s_fmt(w, "adt%u", t->id);
    }
    default:
        return s_fmt(w, "k%u", (unsigned)lv_ty_kind(t));
    }
}

/* The box typedef for an array type, emitted on first use. Returns the
   typedef name, or NULL when the array's C declaration cannot be spelled. */
const char *emit_array_box(EmitCx *cx, const Type *t) {
    Cw *w;
    const char *decl, *name;

    if (cx == NULL || cx->w == NULL || t == NULL ||
        lv_ty_kind(t) != TY_ARRAY)
        return NULL;
    w = cx->w;
    decl = ctype_of_decl(w, t, "d");
    if (decl == NULL)
        return NULL;
    name = s_fmt(w, "sc_arrw_%s", box_suffix(w, t));
    if (!cw_once_shared(w, name))
        return name;
    cw_printf(w, CW_TYPES, "typedef struct { %s; } %s;\n", decl, name);
    return name;
}

/* The two byte-copy helpers of a box, each emitted only where a use asks for
   it. They are emitted separately because clang's -Wunused-function warns
   about a static inline that is never called, and the translated-test runner
   turns warnings into errors: a prototype that only boxes a parameter needs
   neither helper, a result needs only `wrap`, an assignment only `store`.
   Copying the object representation through `unsigned char` is what C99
   defines for any object, works recursively for nested arrays and structs,
   and needs no <string.h> (the generated C stays within the freestanding
   headers). */
static const char *array_helper(EmitCx *cx, const Type *t, bool wrap) {
    Cw *w;
    const char *name, *fn;

    name = emit_array_box(cx, t);
    if (name == NULL)
        return NULL;
    w = cx->w;
    fn = s_fmt(w, "%s_%s", name, wrap ? "wrap" : "store");
    if (!cw_once(w, fn))
        return fn;
    if (wrap)
        cw_printf(w, CW_HELPERS,
                  "static inline %s %s(const void *src)\n"
                  "{\n"
                  "    %s r;\n"
                  "    unsigned char *d = (unsigned char *)&r;\n"
                  "    const unsigned char *s = (const unsigned char *)src;\n"
                  "    size_t i;\n"
                  "    for (i = 0; i < sizeof r; i++)\n"
                  "        d[i] = s[i];\n"
                  "    return r;\n"
                  "}\n\n",
                  name, fn, name);
    else
        cw_printf(w, CW_HELPERS,
                  "static inline void %s(void *dst, const void *src)\n"
                  "{\n"
                  "    unsigned char *d = (unsigned char *)dst;\n"
                  "    const unsigned char *s = (const unsigned char *)src;\n"
                  "    size_t i;\n"
                  "    for (i = 0; i < sizeof(%s); i++)\n"
                  "        d[i] = s[i];\n"
                  "}\n\n",
                  fn, name);
    return fn;
}

const char *emit_array_wrap_fn(EmitCx *cx, const Type *t) {
    return array_helper(cx, t, true);
}

const char *emit_array_store_fn(EmitCx *cx, const Type *t) {
    return array_helper(cx, t, false);
}

/* The wrapped-value expression text for an array-typed argument. */
const char *emit_array_wrap(EmitCx *cx, const Type *t, const char *arr) {
    const char *fn = emit_array_wrap_fn(cx, t);

    if (fn == NULL || arr == NULL)
        return NULL;
    return s_fmt(cx->w, "%s(%s)", fn, arr);
}

/* an array-typed parameter is a box struct value, so naming the
   parameter in an expression names its array member -- the raw C array the
   rest of the emitter indexes, borrows and passes. */
static const char *var_text(EmitCx *cx, const HirDef *d) {
    const char *nm = emit_name(cx, d);

    if (nm == NULL)
        return NULL;
    if (lv_def_kind(d) == DK_PARAM &&
        lv_ty_kind(lv_def_type(d)) == TY_ARRAY)
        return s_fmt(cx->w, "%s.d", nm);
    return nm;
}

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

static bool is_float_ty(const Type *t) {
    PrimKind p;

    if (lv_ty_kind(t) != TY_PRIM)
        return false;
    p = lv_ty_prim(t);
    return p == P_F32 || p == P_F64;
}

static const char *ex(EmitCx *cx, const HirExpr *e);
static const char *expr_kind_name(int kind);

/* emit_variant.c: Q127 lowers the implicit `E.from_int(n)`. */
const char *ex_from_int(EmitCx *cx, const HirExpr *e);

/* Q179 / language.md §3.2 and §6.4 make a folded
   prelude intrinsic a compile-time constant expression: the interpreter
   folds its value (ct/interp_expr.c's HX_CALL case) and the value, not the
   call, is what the CT stage holds. Two call shapes fold there:

   - the member-call shape `T.min_value` / `T.max_value` of an integer
     type, recognised by name as before;
   - a plain call of an intrinsic declaration in a compiler-provided unit,
     looked up in the interpreter's own registry (ct_intrinsic_for) by the
     callee's unit and declared name. That registry is the builtin table:
     prelude `eval`/`error`/`file`/`line`, std/target's five target queries
     and std/meta's `comptime fn` queries. Of those, the ones that fold to a value
     with a C constant spelling and are emitted here are `line` (CV_INT at
     the call's source line) and `file` (CV_STR at the call's source path),
     plus std/target's intrinsic constants (folded as const definitions);
     `error` traps and does not fold, and `eval` returns a token, so
     neither produces a spellable constant (emit_const_scalar's switch leaves
     them on the refused expression path). A std/meta `comptime fn` query is
     expanded to a literal before lowering and never reaches here as a call.

   The callee must be a bodiless DK_FN in a provided unit, so an ordinary
   user function (or a provided unit's ordinary helper) is never recognised
   and still reaches the expression path and its C99 6.6p7 refusal; a user
   function cannot even be named `line` (E209). */
static bool call_is_folded_intrinsic(const EmitCx *cx, const HirExpr *e) {
    const HirExpr *cal;
    const HirDef *cd;
    uint32_t ck;
    const char *nm;

    if (!e || lv_expr_kind(e) != HX_CALL)
        return false;
    cal = lv_expr_a(e);
    ck = lv_expr_kind(cal);
    nm = cx && cx->tctx ? tyctx_sym_str(cx->tctx, lv_expr_name(cal)) : NULL;
    if ((ck == HX_QUAL || ck == HX_MEMBER) && nm != NULL &&
        (strcmp(nm, "min_value") == 0 || strcmp(nm, "max_value") == 0))
        return true;
    if (ck != HX_DEF && ck != HX_QUAL)
        return false;
    cd = lv_expr_def(cal);
    if (!cd || lv_def_kind(cd) != DK_FN || lv_fn_body(cd) != NULL)
        return false;
    /* unit_is_compiler_provided reads the module's flag; it is the authority
       when a std unit was loaded through an interface whose unit copy did not
       carry the flag. */
    if (!unit_is_compiler_provided(cd->unit))
        return false;
    nm = cx && cx->tctx ? tyctx_sym_str(cx->tctx, cd->name) : NULL;
    return nm != NULL && ct_intrinsic_for(cd->unit, nm) != NULL;
}

/* a top-level `const` is a compile-time constant, and the CT stage
   has already folded its initialiser. Re-lowering the written expression as
   run-time code can produce a call to a checked-arithmetic helper (division,
   remainder, a shift, a narrowing cast all lower to a `sc_*` helper), and C99
   6.6p7 rejects a call in the initialiser of an object with static storage
   duration. For a scalar constant the folded value is already a C constant
   expression, so it is written instead. Kinds with no constant spelling
   (aggregates, enum) keep the expression path below. */
static bool expr_has_call(const EmitCx *cx, const HirExpr *e) {
    const HirExpr *const *v;
    uint32_t n = 0, i;

    if (!e)
        return false;
    if (lv_expr_kind(e) == HX_CALL && !call_is_folded_intrinsic(cx, e))
        return true;
    if (expr_has_call(cx, lv_expr_a(e)) || expr_has_call(cx, lv_expr_b(e)) ||
        expr_has_call(cx, lv_expr_c(e)))
        return true;
    v = lv_expr_list(e, &n);
    for (i = 0; i < n; i++)
        if (expr_has_call(cx, v[i]))
            return true;
    return false;
}

/* the braced constant spelling of a `str` value. The
   runtime's sc_str is `{ const char *ptr; size_t len; }` (runtime/craft_str.h,
   pinned to the TY_STR layout); the literal's bytes are a static array with a
   trailing NUL, so the braced form is a constant expression for every byte
   sequence, an embedded NUL included (`len` is explicit; nothing calls
   strlen). This is the form a static initialiser must use instead of the
   `sc_str_from_c(...)` call, and the aggregate renderers (emit_struct_expr.c,
   emit_index_expr.c) ask emit_str_const_init for it at a field or element
   position. */
static const char *emit_str_braced(EmitCx *cx, const uint8_t *p, size_t n) {
    Cw *w = cx->w;

    cw_include(w, "craft_str.h", false);
    return s_fmt(w, "{ .ptr = %s, .len = %zu }", cstr_bytes(w, p, n), n);
}

/* a string literal standing where an aggregate initialiser wants
   a value (struct field, array/tuple element), rendered as the braced sc_str
   constant when the enclosing aggregate is written as a brace list. Anything
   that is not a literal (a runtime str expression) returns NULL so the caller
   keeps the ordinary expression path. Transparent coercions and the
   C-string-to-str coercion (`c"..."`) are looked through: their value is the
   literal's bytes too. */
const char *emit_str_const_init(EmitCx *cx, const HirExpr *e) {
    const uint8_t *p;
    size_t n = 0;

    if (!cx || !cx->w)
        return NULL;
    while (e != NULL && lv_expr_kind(e) == HK_COERCE) {
        uint32_t co = lv_expr_co_kind(e);

        if (co != CO_ADD_CONST && co != CO_FN_LIT && co != CO_REBORROW &&
            co != CO_STR_FROM_C)
            return NULL;
        e = lv_expr_co_operand(e);
    }
    if (e == NULL || lv_expr_kind(e) != HX_STR)
        return NULL;
    p = lv_expr_str(e, &n);
    return p ? emit_str_braced(cx, p, n) : NULL;
}

const char *emit_const_scalar(EmitCx *cx, const HirDef *d) {
    Cw *w;
    const CtVal *v;

    if (!cx || !cx->w || !d || lv_def_kind(d) != DK_CONST)
        return NULL;
    /* An ordinary call written in a const initialiser keeps its existing
       answer from the expression path (a file-scope call is refused with the
       C99 6.6p7 rule); a folded intrinsic has no call left, so the folded
       value is written. */
    if (expr_has_call(cx, d->as.cnst.init))
        return NULL;
    w = cx->w;
    v = d->as.cnst.cval;
    /* An intrinsic constant (`pub const` of a compiler-provided unit, no
     * initialiser) has no defining C unit: its value is folded here from the
     * CT intrinsic registry, or taken from the interface's recorded value. */
    if (!v && d->as.cnst.init == NULL && cx->sema &&
        ct_eval_const(cx->sema, (HirDef *)d, &v) != 0)
        v = NULL;
    if (!v)
        return NULL;
    switch (v->k) {
    case CV_BOOL:
        cw_include(w, "stdbool.h", true);
        return v->as.b ? "true" : "false";
    case CV_CHAR:
        return cint_lit(w, IK_CHAR, v->as.ch, false);
    case CV_STR:
        /* a `str` const used to lower to `sc_str_from_c("hi")`,
           a call, which C99 6.6p7 rejects in a static initialiser. The
           braced constant form is the static-initialiser spelling. */
        return emit_str_braced(cx, (const uint8_t *)v->as.s.p, v->as.s.n);
    case CV_ENUM: {
        /* A unit enum variant (a std/target constant, or a folded enum
         * constant): ex_variant renders the same value a written variant
         * does, from a one-node view of it. */
        const HirDef *en = v->as.agg.def;
        const Type *et = lv_def_type(d);
        HirExpr tmp;

        if (!en || lv_def_kind(en) != DK_ENUM || lv_ty_kind(et) != TY_ADT ||
            v->as.agg.variant >= en->as.en.variants.n)
            return NULL;
        memset(&tmp, 0, sizeof tmp);
        tmp.kind = HX_DEF;
        tmp.ty = et;
        tmp.def = en->as.en.variants.v[v->as.agg.variant];
        return ex_variant(cx, &tmp);
    }
    case CV_INT: {
        IntKind k = ik_of(lv_def_type(d));
        bool neg = v->sgn && v->as.i < 0;
        uint64_t mag = neg ? (uint64_t)0 - (uint64_t)v->as.i
                           : (uint64_t)v->as.i;

        if (k == IK_COUNT)
            return NULL;
        return cint_lit(w, k, mag, neg);
    }
    default:
        return NULL;
    }
}

/* Public wrapper for the specialised emitters (emit_struct_expr.c,
   emit_index_expr.c). Keeping `ex` private means the dispatch stays in one
   translation unit while callers get the same rules. */
const char *emit_text(EmitCx *cx, const HirExpr *e) {
    return ex(cx, e);
}

/* an operator whose operand failed used to return NULL, so the
   top-level emit_expr_sec reported the enclosing node (`unsupported construct
   HX_BINARY`) instead of the unsupported operand that is the actual cause.
   The first failure records the deepest failing node in cx->err; the
   top-level reporter only fills an empty message, so its own kind cannot
   overwrite this one. Exposed for emit_index_expr.c's sub_binary. */
void emit_note_unsupported(EmitCx *cx, const HirExpr *e) {
    int kind;
    const char *name;

    if (!cx || !e || cx->err[0] != 0)
        return;
    kind = (int)lv_expr_kind(e);
    name = expr_kind_name(kind);
    if (name != NULL)
        snprintf(cx->err, sizeof cx->err,
                 "E600-slice: unsupported construct %s (node kind %d)",
                 name, kind);
    else
        snprintf(cx->err, sizeof cx->err,
                 "E600-slice: unsupported construct (node kind %d)", kind);
}

/* sizeof/alignof lower to the constant the layout model already
   produced for the type (the same model cdecl_types.c and ct/hir_layout.c's
   szof consult). The model is the one the type checker used (the target's
   configuration), falling back to the host model when a writer carries none
   -- the same fallback cint.c and chelp_arith.c take. A type whose layout
   the model cannot decide was already reported by the checker, so no number
   is invented here. */
static const LayoutModel *sizeof_model(const EmitCx *cx, LayoutModel *hostm) {
    TargetCfg host;
    const TargetCfg *cfg = NULL;

    if (cx->model != NULL)
        return cx->model;
    if (cx->sema != NULL)
        cfg = cx->sema->opts.tcfg;
    if (cfg == NULL) {
        tcfg_host(&host);
        cfg = &host;
    }
    layout_model_from(cfg, hostm);
    return hostm;
}

static const char *ex_sizeof(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirTy *ht = e->tyarg;
    const Type *t = ht ? ht->ty : NULL;
    const LayoutTypeOps *ops;
    const LayoutModel *m;
    LayoutModel hostm;
    Layout l;
    bool align = lv_expr_kind(e) == HX_ALIGNOF;

    /* The type checker elaborates tyarg and caches the result; a path that
       reaches the emitter without a checked type re-elaborates the same way
       check_sizeof does rather than guessing a layout. */
    if (t == NULL && ht != NULL && cx->tc != NULL)
        t = ty_elab(cx->tc, (HirTy *)(void *)ht, TYOF_LOCAL);
    if (t == NULL || (t->flags & TF_HAS_PARAM))
        return NULL;
    ops = tc_layout_ops(cx->tctx);
    m = sizeof_model(cx, &hostm);
    if (ops == NULL || m == NULL ||
        !layout_type(m, ops, t, cx->arena, &l))
        return NULL;
    return s_fmt(w, "((size_t)%" PRIu64 ")", align ? l.align : l.size);
}

static const char *ex_unary(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *a = lv_expr_a(e);
    const char *x;
    IntKind k;

    if (lv_expr_op(e) == UN_NEG && a && lv_expr_kind(a) == HX_INT) {
        k = ik_of(lv_expr_type(e));

        if (k == IK_COUNT)
            return NULL;
        return cint_lit(w, k, lv_expr_u64(a), true);
    }
    x = ex(cx, a);
    if (!x)
        return NULL;

    switch (lv_expr_op(e)) {
    case UN_NEG:
        if (is_float_ty(lv_expr_type(e)))
            return s_fmt(w, "(-(%s))", x);
        k = ik_of(lv_expr_type(e));
        return k == IK_COUNT ? NULL : chelp_neg(w, k, x);
    case UN_NOT:
        return s_fmt(w, "(!(%s))", x);
    case UN_BITNOT:
        k = ik_of(lv_expr_type(e));
        return k == IK_COUNT ? NULL : chelp_not(w, k, x);
    case UN_DEREF:
        return s_fmt(w, "(*(%s))", x);
    case UN_ADDR:
    case UN_MUTADDR:
        return s_fmt(w, "(&(%s))", x);
    default:
        return NULL;
    }
}

static const char *ex_binary(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *a = lv_expr_a(e), *b = lv_expr_b(e);
    const Type *ot;
    const char *l, *r, *fn;
    IntKind k;
    unsigned op = lv_expr_op(e);

    l = ex(cx, a);
    if (!l) {
        emit_note_unsupported(cx, a);
        return NULL;
    }
    r = ex(cx, b);
    if (!r) {
        emit_note_unsupported(cx, b);
        return NULL;
    }
    ot = lv_expr_type(a);
    k = ik_of(ot);

    switch (op) {
    case BIN_ADD:
    case BIN_SUB:
    case BIN_MUL: {
        char c = op == BIN_ADD ? '+' : op == BIN_SUB ? '-' : '*';

        /* pointer arithmetic is part of the language inside
           `unsafe` (language.md §7.3), and the checker gives `p + i` / `p - i`
           on a `ptr(T)` the pointer type back (§7.1: the result has the same
           type as its operand). There was no arm here, so every such
           expression fell to E600-slice HX_BINARY. C99 6.5.6p8 defines
           `ptr + integer` and `ptr - integer` scaled by sizeof(*ptr), which is
           exactly the required pointer arithmetic, so the bare C operator is
           the lowering. A pointer pair (`p - q`) never reaches the emitter:
           ops_bin.c rejects it with E300, and §7.3 gives the result the
           operand's pointer type, so only ptr +- integer is in the language. */
        if (lv_ty_kind(ot) == TY_PTR &&
            (op == BIN_ADD || op == BIN_SUB))
            return s_fmt(w, "((%s) %c (%s))", l, c, r);
        if (k != IK_COUNT)
            return chelp_wrap(w, k, c, l, r);
        if (is_float_ty(ot))
            return s_fmt(w, "((%s) %c (%s))", l, c, r);
        return NULL;
    }
    case BIN_DIV:
    case BIN_REM: {
        bool rem = op == BIN_REM;

        if (k != IK_COUNT) {
            bool neg = false;
            uint64_t mag = 0;
            const CInt *ci = emit_cint(w, k);

            /* A nonzero constant divisor can never trap, except for the
               signed MIN / -1 and MIN % -1 overflow case.  Let the host C
               compiler fold and optimize the ordinary operator instead of
               emitting a checked helper call. */
            if (ci && const_int_lit(b, &neg, &mag) && mag != 0 &&
                !(ci->is_signed && neg && mag == 1))
                return s_fmt(w, "((%s) %s (%s))", l, rem ? "%" : "/", r);
            fn = chelp_div(w, k, rem);
            if (!fn)
                return NULL;
            return s_fmt(w, "%s(%s, %s, \"\", 0u, 0u)", fn, l, r);
        }
        if (!rem && is_float_ty(ot))
            return s_fmt(w, "((%s) / (%s))", l, r);
        return NULL;
    }
    case BIN_SHL:
    case BIN_SHR: {
        IntKind ck = ik_of(lv_expr_type(b));

        if (k == IK_COUNT || ck == IK_COUNT)
            return NULL;
        fn = chelp_shift(w, k, ck, op == BIN_SHL);
        if (!fn)
            return NULL;
        return s_fmt(w, "%s(%s, %s, \"\", 0u, 0u)", fn, l, r);
    }
    case BIN_LT:  return s_fmt(w, "((%s) < (%s))", l, r);
    case BIN_LE:  return s_fmt(w, "((%s) <= (%s))", l, r);
    case BIN_GT:  return s_fmt(w, "((%s) > (%s))", l, r);
    case BIN_GE:  return s_fmt(w, "((%s) >= (%s))", l, r);
    case BIN_EQ:
    case BIN_NE: {
        bool ne = op == BIN_NE;

        /* LE-H10: a `str` is a struct, so a C `==` is a struct comparison
           (rejected by C99) rather than the byte comparison the language
           defines; sc_str_eq is that comparison. `!=` is its negation. */
        if (lv_ty_kind(lv_expr_type(a)) == TY_STR) {
            cw_include(w, "craft_str.h", false);
            return s_fmt(w, "%ssc_str_eq(%s, %s)", ne ? "!" : "", l, r);
        }
        return s_fmt(w, ne ? "((%s) != (%s))" : "((%s) == (%s))", l, r);
    }
    case BIN_LAND: return s_fmt(w, "((%s) && (%s))", l, r);
    case BIN_LOR:  return s_fmt(w, "((%s) || (%s))", l, r);
    case BIN_BITAND: return s_fmt(w, "((%s) & (%s))", l, r);
    case BIN_BITOR:  return s_fmt(w, "((%s) | (%s))", l, r);
    case BIN_BITXOR: return s_fmt(w, "((%s) ^ (%s))", l, r);
    default:
        return NULL;
    }
}

static const char *ex_cast(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *a = lv_expr_a(e);
    const Type *to = lv_expr_type(e);
    const Type *from_ty = lv_expr_type(a);
    const char *x, *ct, *fn;
    IntKind from, tk;

    x = ex(cx, a);
    if (!x)
        return NULL;
    from = ik_of(from_ty);
    tk = ik_of(to);
    /* LE-C4: a float source into an integer target is C99 6.3.1.4p1
       undefined when the truncated value is out of range or the value is
       NaN, and language.md §4.8 requires a trap there. chelp_f2i tests the
       value first; a raw `((T)(x))` never did, because the integer-to-integer
       helper below only guards the non-float cases. */
    if (from == IK_COUNT && tk != IK_COUNT && is_float_ty(from_ty)) {
        fn = chelp_f2i(w, tk, lv_ty_prim(from_ty) == P_F32);
        if (fn)
            return s_fmt(w, "%s(%s, \"\", 0u, 0u)", fn, x);
    }
    if (from != IK_COUNT && tk != IK_COUNT) {
        if (cx->static_init) {
            /* C99 6.6p7 rejects inline helper calls in static initializers;
               fold to a plain C cast when emitting a const aggregate item. */
            ct = ctype_of(w, to);
            if (!ct)
                return NULL;
            return s_fmt(w, "((%s)(%s))", ct, x);
        }
        fn = chelp_cast_int(w, from, tk);
        if (fn)
            return s_fmt(w, "%s(%s, \"\", 0u, 0u)", fn, x);
    }
    ct = ctype_of(w, to);
    if (!ct)
        return NULL;
    if ((lv_ty_kind(from_ty) == TY_FN &&
         (lv_ty_kind(to) == TY_FN || lv_ty_kind(to) == TY_PTR || tk != IK_COUNT)) ||
        (lv_ty_kind(to) == TY_FN &&
         (lv_ty_kind(from_ty) == TY_PTR || from != IK_COUNT))) {
        cw_include(w, "stdint.h", true);
        return s_fmt(w, "((%s)(uintptr_t)(%s))", ct, x);
    }
    return s_fmt(w, "((%s)(%s))", ct, x);
}

static bool is_c_char_ptr_ty(const Type *t) {
    if (lv_ty_kind(t) != TY_PTR)
        return false;
    t = lv_ty_elem(t);
    if (lv_ty_kind(t) == TY_CONST)
        t = lv_ty_elem(t);
    return lv_ty_kind(t) == TY_PRIM && lv_ty_prim(t) == P_C_CHAR;
}

/* a literal whose bytes are not all printable ASCII may contain a NUL,
   which `sc_str_from_c`/strlen would truncate; such a literal becomes a
   file-scope byte array plus an explicit length instead. */
static bool str_plain(const uint8_t *p, size_t n) {
    size_t i;

    for (i = 0; i < n; i++)
        if (p[i] < 0x20 || p[i] > 0x7e)
            return false;
    return true;
}

/* the base hash is 64-bit FNV; the low `lit_hash_bits` are kept. A test
   lowers the width to force a collision; production keeps all 64. */
static unsigned lit_hash_bits = 64;

void emit_str_lit_hash_bits(unsigned bits) {
    lit_hash_bits = bits == 0 || bits > 64 ? 64 : bits;
}

static uint64_t str_hash(const uint8_t *p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    size_t i;

    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    h ^= (uint64_t)n;
    if (lit_hash_bits < 64)
        h &= (UINT64_C(1) << lit_hash_bits) - 1;
    return h;
}

/* One emitted sc_slit_* name and the bytes it stands for. Keeping the bytes
   lets emit_str_lit tell a genuine repeat (same bytes -> reuse the name) from
   a hash collision (different bytes, same base name -> add a suffix). */
typedef struct ScLitRec {
    const uint8_t *p;
    size_t n;
    char *name;
} ScLitRec;

static ScLitRec *lit_slot(EmitCx *cx) {
    Arena *a = cw_arena(cx->w);

    if (cx->nlits == cx->caplits) {
        uint32_t cap = cx->caplits ? cx->caplits * 2 : 16;
        ScLitRec *v = arena_alloc(a, cap * sizeof *v);

        if (cx->nlits)
            memcpy(v, cx->lits, cx->nlits * sizeof *v);
        cx->lits = v;
        cx->caplits = cap;
    }
    return &((ScLitRec *)cx->lits)[cx->nlits++];
}

const char *emit_str_lit(EmitCx *cx, const uint8_t *p, size_t n) {
    Cw *w = cx->w;
    Arena *a = cw_arena(w);
    const char *lit = cstr_bytes(w, p, n);
    ScLitRec *recs;
    uint64_t h;
    unsigned suffix = 0;
    char name[48];

    cw_include(w, "craft_str.h", false);
    if (str_plain(p, n))
        return s_fmt(w, "sc_str_from_c(%s)", lit);
    h = str_hash(p, n);
    recs = cx->lits;
    for (;;) {
        uint32_t i;

        if (suffix == 0)
            snprintf(name, sizeof name, "sc_slit_%016llx", (unsigned long long)h);
        else
            snprintf(name, sizeof name, "sc_slit_%016llx_%u",
                     (unsigned long long)h, suffix);
        for (i = 0; i < cx->nlits; i++)
            if (strcmp(recs[i].name, name) == 0)
                break;
        if (i == cx->nlits)
            break;                       /* the name is free */
        if (recs[i].n == n && memcmp(recs[i].p, p, n) == 0)
            return s_fmt(w, "sc_str_lit(%s, %zu)", name, n);   /* repeat */
        suffix = suffix == 0 ? 2 : suffix + 1;   /* hash collision: _2, _3,... */
    }
    {
        ScLitRec *r = lit_slot(cx);
        char *nm = arena_strndup(a, name, strlen(name));
        uint8_t *cp = arena_alloc(a, n ? n : 1);

        if (n)
            memcpy(cp, p, n);
        r->p = cp;
        r->n = n;
        r->name = nm;
        cw_printf(w, CW_HELPERS,
                  "/* %s: literal carries a NUL or a non-printable byte; it is "
                  "kept as a byte array so its explicit length (and any embedded "
                  "NUL) survives, which strlen would not. */\n"
                  "static const char %s[] = %s;\n", nm, nm, lit);
    }
    return s_fmt(w, "sc_str_lit(%s, %zu)", name, n);
}

/* `trap(msg)` and `unreachable` are prelude declarations with no
   body (§13.1), so they have no C definition and no C symbol of their own:
   the mangled name `sc_F4trap` that emit_name builds named a function nobody
   defines, and every program whose tail or statement was a trap -- legal
   since because §8.2 lets a diverging call end a value path --
   checked clean and then failed to compile.

   The lowering reaches the libcraft trap routine of §14.4 directly. A def
   from any other unit is an ordinary function that happens to share the
   name, so it keeps the generic path and its mangled name. */
enum { TRAP_NONE, TRAP_MSG, TRAP_UNREACHABLE };

static int trap_builtin(EmitCx *cx, const HirDef *d) {
    const char *n;

    if (!d || !cx || !cx->tc || lv_def_kind(d) != DK_FN ||
        lv_fn_body(d) != NULL)
        return TRAP_NONE;
    if (!unit_is_compiler_provided(lv_def_unit(d)))
        return TRAP_NONE;
    n = lv_def_text(cx->tctx, d);
    if (!n)
        return TRAP_NONE;
    if (strcmp(n, "trap") == 0)
        return TRAP_MSG;
    if (strcmp(n, "unreachable") == 0)
        return TRAP_UNREACHABLE;
    return TRAP_NONE;
}

/* A result type of void: a statement position, or a `diverges` function whose
   call stands alone. `void` is the primitive P_VOID, not a type kind. */
static bool is_void(const Type *t) {
    return lv_ty_kind(t) == TY_PRIM && lv_ty_prim(t) == P_VOID;
}

/* a diverging call has no result in C, but §8.2 accepts it where any
   type is expected, and coerce.c stamps the call with that expected type (it
   builds no coercion node, since there is nothing to convert). The position
   needs a value of that type, so a comma expression supplies one that is
   never evaluated: the left operand never returns. `0` also covers a
   pointer (C99 6.3.2.3p3) and a scalar. */
static const char *diverge_value(EmitCx *cx, const Type *want, const char *call) {
    const char *tn;

    if (is_void(want))
        return call;                     /* statement position: no value */

    switch (lv_ty_kind(want)) {
    case TY_ADT: case TY_ARRAY: case TY_TUPLE: case TY_STR:
        /* An aggregate has no scalar zero. ctype_of spells a type-id
           (valid after sizeof and in a cast), so a compound literal gives
           the placeholder value in one spelling for all four kinds. */
        tn = ctype_of(cx->w, want);
        if (tn)
            return s_fmt(cx->w, "(%s, ((%s){0}))", call, tn);
        return s_fmt(cx->w, "(%s, 0)", call);
    default:
        return s_fmt(cx->w, "(%s, 0)", call);
    }
}

/* The `file, line, col` triple a trapped call takes, read from the call site
   (§14.4: the report names the source position, not an empty location). It
   is emit_index_expr.c's loc_args again: `__LINE__` would name a line of the
   generated C, not of the source. */
static const char *trap_loc(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const char *file;
    unsigned line = 0, col = 0;
    Pos at = lv_expr_pos(e);

    /* A trap written in a macro's quote reports the outer call site in
     * run-time code (spec/lib/assert.md L-assert-2, Q153): the node carries
     * the quote's origin chain, whose outermost link is the user's call. */
    if (cx->sema && e->ast)
        at = node_call_pos(cx->sema->ast, e->ast);
    cw_pos_loc(w, at, &file, &line, &col);
    return s_fmt(w, "%s, %uu, %uu",
                 cstr_bytes(w, (const uint8_t *)file, strlen(file)), line, col);
}

/* The C spelling of a prelude trap call. `unreachable` has the kind of
   §14.4 and no message. `trap(msg)` passes its bytes to sc_trap_op, whose
   `what` is the C string the routine reports; sc_cstr is the conversion the
   foreign boundary already uses for a `str` handed to C. Neither form
   allocates. */
static const char *trap_call(EmitCx *cx, const HirExpr *e, int kind) {
    Cw *w = cx->w;
    const HirExpr *const *args;
    const char *msg, *loc;
    uint32_t n = 0;

    cw_include(w, "craft_trap.h", false);
    loc = trap_loc(cx, e);
    if (!loc)
        return NULL;
    if (kind == TRAP_UNREACHABLE)
        return s_fmt(w, "sc_trap(%s, SC_TRAP_UNREACHABLE)", loc);
    args = lv_expr_list(e, &n);
    if (n != 1 || !args[0])
        return NULL;
    msg = ex(cx, args[0]);
    if (!msg)
        return NULL;
    cw_include(w, "craft_str.h", false);
    return s_fmt(w, "sc_trap_op(%s, SC_TRAP_UNREACHABLE, sc_cstr(%s), 0, "
                    "sc_val_u(0), sc_val_u(0))", loc, msg);
}

/* Q127: `E.from_int(n)` is the implicit plain-enum associated
   function, not a method dispatch; hir_core.c leaves its HX_CALL/HX_MEMBER
   shape in place and emit_variant.c lowers it. Recognised here with the same
   shape the typer uses (call.c's from_int_call) so a plain function-field
   member call is not claimed. */
static bool from_int_call(const EmitCx *cx, const HirExpr *cal) {
    const HirExpr *b;
    const HirDef *d;
    const char *nm;
    uint32_t k;

    if (!cal || lv_expr_kind(cal) != HX_MEMBER)
        return false;
    b = lv_expr_a(cal);
    k = lv_expr_kind(b);
    if (k != HX_DEF && k != HX_QUAL)
        return false;
    d = lv_expr_def(b);
    if (!d || lv_def_kind(d) != DK_ENUM)
        return false;
    nm = cx && cx->tctx ? tyctx_sym_str(cx->tctx, lv_expr_name(cal)) : NULL;
    return nm != NULL && strcmp(nm, "from_int") == 0;
}

/* Q166: `str.from_bytes(b)` is the unchecked byte view over a u8 array or
   slice. It has no HirDef body (method.c's str_associated types it), so the
   generic call path could not name it and failed with HX_CALL unsupported.
   Lower it to a static inline view helper that keeps the pointer and length. */
static const char *ex_str_from_bytes(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *cal = lv_expr_a(e), *base, *arg, *const *args;
    const HirDef *bd;
    const Type *at;
    const char *nm, *x, *p;
    uint32_t n = 0;
    uint64_t alen = 0;

    if (!cal || lv_expr_kind(cal) != HX_MEMBER)
        return NULL;
    nm = cx->tctx ? tyctx_sym_str(cx->tctx, lv_expr_name(cal)) : NULL;
    if (!nm || strcmp(nm, "from_bytes") != 0)
        return NULL;
    base = lv_expr_a(cal);
    if (!base || lv_expr_kind(base) != HX_DEF)
        return NULL;
    bd = lv_expr_def(base);
    if (!bd || lv_def_kind(bd) != DK_PRIM ||
        strcmp(lv_def_text(cx->tctx, bd), "str") != 0)
        return NULL;
    args = lv_expr_list(e, &n);
    if (n != 1 || !args[0])
        return NULL;
    arg = args[0];
    at = ty_prune(lv_expr_type(arg));
    if (!at)
        return NULL;
    x = ex(cx, arg);
    if (!x)
        return NULL;
    cw_include(w, "craft_str.h", false);
    if (cw_once(w, "helper:str_view_bytes"))
        cw_printf(w, CW_HELPERS,
                  "static inline sc_str sc_str_bytes_view(const uint8_t *p, "
                  "size_t n)\n{\n    sc_str s;\n\n    s.ptr = "
                  "(const char *)p;\n    s.len = n;\n    return s;\n}\n\n");
    switch (lv_ty_kind(at)) {
    case TY_ARRAY:
        if (!lv_ty_len_val(at, &alen))
            return NULL;
        p = s_fmt(w, "(const uint8_t *)(%s)", x);
        return s_fmt(w, "sc_str_bytes_view(%s, %" PRIu64 "u)", p, alen);
    case TY_SLICE:
    case TY_SLICE_MUT:
        p = s_fmt(w, "(const uint8_t *)((%s).ptr)", x);
        return s_fmt(w, "sc_str_bytes_view(%s, (%s).len)", p, x);
    default:
        return NULL;
    }
}

static const char *ex_call(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *cal = lv_expr_a(e);
    const HirDef *cd = NULL;
    const Type *ft = NULL;
    const HirExpr *const *args;
    const char *fn, *acc = "";
    uint32_t n, i, np = 0;
    bool foreign = false;

    if (cal) {
        uint32_t ck = lv_expr_kind(cal);

        if (ck == HX_DEF || ck == HX_QUAL)
            cd = lv_expr_def(cal);
    }
    /* a call is not a constant expression (C99 6.6p7), and an
       object with static storage duration may only be initialised by one. A
       `var` initialiser at file scope reaches here through the same call
       renderer as a call in a function body, and emitting `static int g =
       f(1);` left the C compiler to reject the file with "initializer element
       is not constant". `cx->indent` is 0 exactly outside a function body
       (emit_fn raises it around the block), so the refusal is made here, at
       the call, and names the rule instead of surfacing as a generic
       E600-slice from whichever aggregate happened to contain the call. */
    if (cx->indent == 0) {
        const char *nm = cd ? lv_def_text(cx->tctx, cd) : NULL;

        if (nm != NULL)
            snprintf(cx->err, sizeof cx->err,
                     "E600-slice: the call to '%s' in a file-scope initialiser "
                     "is not a constant expression (C99 6.6p7)", nm);
        else
            snprintf(cx->err, sizeof cx->err,
                     "E600-slice: a call in a file-scope initialiser is not a "
                     "constant expression (C99 6.6p7)");
        return NULL;
    }
    if (from_int_call(cx, cal))
        return ex_from_int(cx, e);
    {
        const char *sb = ex_str_from_bytes(cx, e);

        if (sb)
            return sb;
    }
    if (cd) {
        ft = lv_def_type(cd);
        np = lv_ty_fn_nparams(ft);
        foreign = lv_def_kind(cd) == DK_FOREIGN_FN ||
                  (lv_def_flags(cd) & DF_FOREIGN) != 0 ||
                  (lv_def_kind(cd) == DK_FN && lv_fn_body(cd) == NULL &&
                   (lv_def_flags(cd) & DF_UNSAFE) != 0);
    }
    {
        int tk = trap_builtin(cx, cd);

        if (tk != TRAP_NONE) {
            const char *s = trap_call(cx, e, tk);

            return s ? diverge_value(cx, lv_expr_type(e), s) : NULL;
        }
    }
    if (cd && foreign)
        fn = lv_def_text(cx->tctx, cd);      /* the C symbol, never mangled */
    else if (cd && (lv_def_kind(cd) == DK_FN || lv_def_kind(cd) == DK_METHOD)) {
        if (lv_fn_needs_mono(cd)) {
            snprintf(cx->err, sizeof cx->err,
                     "E600-slice: call to generic function '%s' is not lowered yet",
                     lv_def_text(cx->tctx, cd));
            return NULL;
        }
        fn = emit_name(cx, cd);
    } else
        fn = ex(cx, cal);
    if (!fn)
        return NULL;


    args = lv_expr_list(e, &n);
    for (i = 0; i < n; i++) {
        const char *a = ex(cx, args[i]);
        bool to_c;

        if (!a)
            return NULL;
        /* keyed on the declared parameter type (or, for a foreign
           variadic tail, on the declaration itself), never on the name. */
        to_c = lv_ty_kind(lv_expr_type(args[i])) == TY_STR;
        if (to_c && i < np)
            to_c = is_c_char_ptr_ty(lv_ty_fn_param(ft, i));
        else if (to_c)
            to_c = foreign && lv_ty_fn_variadic(ft);
        if (to_c) {
            cw_include(w, "craft_str.h", false);
            a = s_fmt(w, "sc_cstr(%s)", a);
        }
        /* the default argument promotion table lives once, in
           emit_foreign.c, and is applied here for the variadic tail so this
           real path and every verifier agree. */
        if (foreign && lv_ty_fn_variadic(ft) && i >= np) {
            const char *cast = emit_variadic_promotion(lv_expr_type(args[i]));

            if (cast)
                a = s_fmt(w, "(%s)(%s)", cast, a);
        }
        /* an array-typed parameter is passed by value as the box
           struct, so the argument's array expression (a raw C array lvalue or
           an array compound literal) is wrapped at the call. */
        if (cd && !foreign && i < np &&
            lv_ty_kind(lv_ty_fn_param(ft, i)) == TY_ARRAY) {
            const char *wa = emit_array_wrap(cx, lv_ty_fn_param(ft, i), a);

            if (wa == NULL)
                return NULL;
            a = wa;
        }
        acc = s_fmt(w, "%s%s%s", acc, i ? ", " : "", a);
    }
    /* a user function declared `diverges` and a trusted foreign
       diverging declaration (§8.2, §13.4) return void in C too, so the same
       placeholder value is needed when §8.2 let such a call stand where a
       value was expected. Nothing after it is reachable, so the comma
       expression's right operand never runs. Only a call the checker names
       diverging takes this shape: an ordinary call is a plain C call. */
    /* setjmp/longjmp are compiler intrinsics in old lowering: emit the C99
       call directly with the storage cast and ensure <setjmp.h> is included,
       mirroring intrin_setjmp_emit in the new lowering pipeline. */
    {
        const char *nm = cd ? lv_def_text(cx->tctx, cd) : NULL;
        if (nm && (strcmp(nm, "setjmp") == 0 || strcmp(nm, "longjmp") == 0)) {
            if (cw_once(w, "hdr:setjmp.h"))
                cw_printf(w, CW_INCLUDES, "#include <setjmp.h>\n");
            if (strcmp(nm, "setjmp") == 0) {
                const char *a0 = (n > 0 && args) ? ex(cx, args[0]) : NULL;
                if (n > 0 && !a0)
                    return NULL;
                acc = s_fmt(w, "setjmp(*(jmp_buf *)(%s))", a0 ? a0 : "0");
            } else {
                const char *a0 = (n > 0 && args) ? ex(cx, args[0]) : NULL;
                const char *a1 = (n > 1 && args) ? ex(cx, args[1]) : NULL;
                if ((n > 0 && !a0) || (n > 1 && !a1))
                    return NULL;
                acc = s_fmt(w, "longjmp(*(jmp_buf *)(%s), (int)(%s))",
                            a0 ? a0 : "0", a1 ? a1 : "1");
            }
        } else {
            acc = s_fmt(w, "%s(%s)", fn, acc);
        }
    }
    /* a user function that returns an array returns the box struct;
       the result expression is its array member, which C99 6.2.4p8 gives
       temporary lifetime to the end of the full expression, so indexing it,
       passing it on or copying it out all see the array. */
    if (cd && !foreign && lv_ty_kind(lv_ty_fn_result(ft)) == TY_ARRAY) {
        if (emit_array_box(cx, lv_ty_fn_result(ft)) == NULL)
            return NULL;
        acc = s_fmt(w, "(%s).d", acc);
    }
    if (cd && (lv_def_flags(cd) & DF_DIVERGES) != 0)
        return diverge_value(cx, lv_expr_type(e), acc);
    return acc;
}

/* Is E an lvalue in the C the emitter writes, so `&(E)` is an address? A
   call, a literal, an aggregate literal or an arithmetic expression is not;
   the borrow of such a value needs a temporary (HK_BORROW_CORE). */
static bool borrow_lvalue(const HirExpr *e) {
    const HirDef *d;

    if (!e)
        return false;
    switch (lv_expr_kind(e)) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
        d = lv_expr_def(e);
        if (!d)
            return false;
        switch (lv_def_kind(d)) {
        case DK_LOCAL: case DK_PARAM: case DK_CONST: case DK_VAR:
            return true;
        default:
            return false;
        }
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
    case HX_INDEX:
        if (lv_expr_kind(e) == HK_DEREF_BI)
            return true;
        return lv_expr_a(e) != NULL && borrow_lvalue(lv_expr_a(e));
    case HX_DEREF:
        return true;
    case HX_UNARY:
        return lv_expr_op(e) == UN_DEREF && lv_expr_a(e) != NULL &&
               borrow_lvalue(lv_expr_a(e));
    case HK_COERCE: {
        uint32_t co = lv_expr_co_kind(e);

        if (co == CO_ADD_CONST || co == CO_FN_LIT || co == CO_REBORROW)
            return borrow_lvalue(lv_expr_co_operand(e));
        return false;
    }
    case HX_MEMBER:
        return lv_expr_a(e) != NULL && borrow_lvalue(lv_expr_a(e));
    case HX_QUAL:
        if (lv_expr_name(e) != 0 && lv_expr_a(e) != NULL)
            return borrow_lvalue(lv_expr_a(e));
        d = lv_expr_def(e);
        if (!d)
            return false;
        switch (lv_def_kind(d)) {
        case DK_LOCAL: case DK_PARAM: case DK_CONST: case DK_VAR:
            return true;
        default:
            return false;
        }
    default:
        return false;
    }
}

static const char *ex(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    uint32_t k;

    if (!e)
        return NULL;
    k = lv_expr_kind(e);
    switch (k) {
    case HX_INT: {
        IntKind ik = ik_of(lv_expr_type(e));

        return ik == IK_COUNT ? NULL : cint_lit(w, ik, lv_expr_u64(e), false);
    }
    case HX_FLOAT: {
        const char *txt = lv_expr_float(e);
        bool f32;

        if (!txt)
            return NULL;
        f32 = lv_ty_kind(lv_expr_type(e)) == TY_PRIM &&
              lv_ty_prim(lv_expr_type(e)) == P_F32;
        return cfloat_lit(w, strtod(txt, NULL), f32);
    }
    case HX_BOOL:
        /* the literal spells C's `true`/`false`, and nothing on the
           path from a condition to the C text prints the `bool` *type*, so
           ctype.c's include hook never fired for
           `if false {... }` and the C compiler saw an undeclared `false`.
           The header is asked for where the literal is written: a program
           that never mentions `bool` and never writes a bool literal still
           emits no <stdbool.h>. */
        cw_include(w, "stdbool.h", true);
        return lv_expr_bool(e) ? "true" : "false";
    case HX_CHAR:
        return cint_lit(w, IK_CHAR, lv_expr_char(e), false);
    case HX_STR: {
        size_t n = 0;
        const uint8_t *p = lv_expr_str(e, &n);

        if (!p)
            return NULL;
        return emit_str_lit(cx, p, n);
    }
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *d = lv_expr_def(e);
        DefKind dk;

        /* LE-C1: a field of a value has no def of its own, so HX_QUAL with no
           def is the member-access form and belongs to the struct emitter.
           The old `if (!d) return NULL;` ran before that fallback, so the
           case could never be reached. */
        if (!d) {
            if (k == HX_QUAL)
                return ex_struct(cx, e);
            return NULL;
        }
        dk = lv_def_kind(d);
        /* An intrinsic constant (no initialiser, provided unit) has no C
         * object: fold its value where it is used (spec/lib/target.md §8). */
        if (dk == DK_CONST && d->as.cnst.init == NULL) {
            const char *folded = emit_const_scalar(cx, d);

            if (folded != NULL)
                return folded;
        }
        if (dk == DK_LOCAL || dk == DK_PARAM || dk == DK_FN ||
            dk == DK_METHOD || dk == DK_FOREIGN_FN || dk == DK_CONST ||
            dk == DK_VAR)
            return var_text(cx, d);
        /* LE-C1: a path naming a variant is a variant construction, and
           ex_variant is the only renderer that knows the numeric tag. The
           typer rewrites every construction to HK_VARIANT (variant.c's
           check_variant), so this arm is the fallback that keeps a missed
           rewrite from silently becoming a struct literal. */
        if (dk == DK_VARIANT)
            return ex_variant(cx, e);
        return ex_struct(cx, e);
    }
    case HX_NULL:
        /* A `null` that no coercion wrapped is still a null pointer constant,
           and `0` is the spelling C99 6.3.2.3p3 accepts for any pointer
           type. */
        return "0";
    case HK_COERCE: {
        const HirExpr *op = lv_expr_co_operand(e);
        const char *x;
        uint32_t co = lv_expr_co_kind(e);

        /* `null` reaches the emitter as a null coercion. `0` is
           emitted rather than the operand: a cast operand such as
           `((int32_t)0)` is not a null pointer constant, and the whole point
           of the coercion is that the value is one. */
        if (co == CO_NULL)
            return "0";
        x = ex(cx, op);
        if (!x)
            return NULL;
        if (co == CO_STR_FROM_C) {
            cw_include(w, "craft_str.h", false);
            return s_fmt(w, "sc_str_from_c(%s)", x);
        }
        if (co == CO_ADD_CONST || co == CO_FN_LIT || co == CO_REBORROW)
            return x;
        return NULL;
    }
    case HK_BORROW_CORE:
    case HK_DEREF_BI:
    case HK_TEMP: {
        /* `&place` and `*p` arrive as HK_BORROW_CORE / HK_DEREF_BI,
           which are shapes around a sub-expression rather than values with a
           spelling of their own. Without an arm here a pointer-typed
           file-scope item could not be initialised from `(&i) as ptr i32`:
           the cast is lowered, its operand was not. A borrow of a global or
           a function is an address constant (C99 6.6p9), so the result is a
           valid file-scope initialiser. */
        const HirExpr *base = lv_expr_a(e);
        const char *x = ex(cx, base);

        if (!x)
            return NULL;
        if (k == HK_TEMP)
            return x;
        if (k == HK_DEREF_BI)
            return s_fmt(w, "(*(%s))", x);
        /* A borrow of a pointer-wrapping place is a deref-borrow (own/gc,
           Q122) or a reborrow (mut, Q124): the C value is already `T *` (or
           the const equivalent), so emitting `&(x)` would make it `T **`.
           accepts `^g` inside `unsafe`; that exposed this lowering
           shape on an accepted construct. */
        {
            const Type *ot = ty_prune(lv_expr_type(base));

            if (ot && (ot->kind == TY_OWN || ot->kind == TY_GC ||
                       ot->kind == TY_MUT))
                return x;
        }
        /* A method call on a temporary receiver (`err.Errno.current
           .message`) borrows a value with no C lvalue, so `&(call)` is
           not C. A C99 compound literal has the temporary lifetime the
           checker gave the receiver to the end of the statement, and its
           address is a valid `T *`. A one-element array compound
           literal is the form that accepts a struct-valued expression: a
           struct compound literal `(T){e}` initialises the first member
           instead. */
        if (k == HK_BORROW_CORE && !borrow_lvalue(base)) {
            const Type *bt = ty_prune(lv_expr_type(base));
            const char *ct = bt ? ctype_of(w, bt) : NULL;

            if (ct != NULL)
                return s_fmt(w, "(&((%s[1]){%s})[0])", ct, x);
        }
        return s_fmt(w, "(&(%s))", x);
    }
    case HX_SIZEOF:
    case HX_ALIGNOF:
        return ex_sizeof(cx, e);
    case HX_UNARY:
        return ex_unary(cx, e);
    case HX_BINARY:
        return ex_binary(cx, e);
    case HX_CAST:
        return ex_cast(cx, e);
    case HX_CALL:
        return ex_call(cx, e);
    case HX_BLOCK: {
        /* `unsafe { e }` is a block expression, and the typer
           builds it as HX_BLOCK whose body is one tail expression. For
           lowering the wrapper *is* the expression: the checker has already
           decided the block's tokens are trusted (§12.1), and the emitter
           enforces no safety rule of its own, so `unsafe { (&g) as ptr i32 }`
           at file scope is `(&g) as ptr i32`. Without this arm a `var`
           global's address could be taken nowhere at file scope: the plain
           spelling is E401 (7fa4408) and the unsafe one was "global
           initialiser of 'p' is not lowerable".

           Only the value shape is claimed -- no statements, one tail
           expression. A block with statements is a statement list, not a
           value, and stays unlowerable rather than being dropped. */
        const HirBlock *b = lv_expr_block(e);
        uint32_t n = 0;
        const HirExpr *tail;

        if (!b)
            return NULL;
        (void)lv_block_stmts(b, &n);
        tail = lv_block_tail(b);
        if (n != 0 || tail == NULL)
            return NULL;
        return ex(cx, tail);
    }
    default: {
        /* Aggregate emitters live in their own files and return NULL when they
           do not claim the node, so this chain stays the single dispatch point
           while each file keeps its own ownership. */
        const char *r = ex_index(cx, e);

        if (r)
            return r;
        r = ex_variant(cx, e);
        if (r)
            return r;
        r = ex_struct(cx, e);
        if (r)
            return r;
        return NULL;
    }
    }
}

static const char *expr_kind_name(int kind);

bool emit_expr_sec(EmitCx *cx, const HirExpr *e, CwSec sec) {
    const char *s;

    if (!cx || !cx->w)
        return false;
    bind_types(cx->w, cx->tc);
    s = ex(cx, e);
    if (!s) {
        int kind = e ? (int)lv_expr_kind(e) : -1;
        const char *name = expr_kind_name(kind);

        emit_unsupported_sec(cx->w, e, kind, sec);
        /* The emitted C names the construct for a reader of the output, but
           on a failure the driver deletes that C and reports cx->err instead,
           so the same reason is recorded here: a message that sends the
           reader to a file that was removed names nothing. */
        if (cx->err[0] == 0) {
            if (name != NULL)
                snprintf(cx->err, sizeof cx->err,
                         "E600-slice: unsupported construct %s (node kind %d)",
                         name, kind);
            else
                snprintf(cx->err, sizeof cx->err,
                         "E600-slice: unsupported construct (node kind %d)",
                         kind);
        }
        return false;
    }
    cw_printf(cx->w, sec, "%s", s);
    return true;
}

bool emit_expr(EmitCx *cx, const HirExpr *e) {
    return emit_expr_sec(cx, e, CW_FUNCS);
}

/* The HirExprKind spelling, so the E600-slice comment names the construct and
   not only its number. Every kind that can reach the dispatcher is listed;
   an unlisted one still gets the number. */
static const char *expr_kind_name(int kind) {
    switch (kind) {
    case HX_ERR: return "HX_ERR";
    case HX_INT: return "HX_INT";
    case HX_FLOAT: return "HX_FLOAT";
    case HX_STR: return "HX_STR";
    case HX_CHAR: return "HX_CHAR";
    case HX_BOOL: return "HX_BOOL";
    case HX_NULL: return "HX_NULL";
    case HX_DURATION: return "HX_DURATION";
    case HX_LOCAL: return "HX_LOCAL";
    case HX_DEF: return "HX_DEF";
    case HX_QUAL: return "HX_QUAL";
    case HX_MEMBER: return "HX_MEMBER";
    case HX_TYPE: return "HX_TYPE";
    case HX_UNARY: return "HX_UNARY";
    case HX_BINARY: return "HX_BINARY";
    case HX_CAST: return "HX_CAST";
    case HX_INDEX: return "HX_INDEX";
    case HX_SLICEOP: return "HX_SLICEOP";
    case HX_CALL: return "HX_CALL";
    case HX_CLOSURE: return "HX_CLOSURE";
    case HX_ARRAY: return "HX_ARRAY";
    case HX_STRUCTLIT: return "HX_STRUCTLIT";
    case HX_TUPLE: return "HX_TUPLE";
    case HX_BORROW: return "HX_BORROW";
    case HX_DEREF: return "HX_DEREF";
    case HX_OR: return "HX_OR";
    case HX_ORELSE: return "HX_ORELSE";
    case HX_TRY: return "HX_TRY";
    case HX_IF: return "HX_IF";
    case HX_MATCH: return "HX_MATCH";
    case HX_BLOCK: return "HX_BLOCK";
    case HX_SIZEOF: return "HX_SIZEOF";
    case HX_ALIGNOF: return "HX_ALIGNOF";
    case HX_QUOTE: return "HX_QUOTE";
    case HX_CTVAL: return "HX_CTVAL";
    case HX_CTBYTES: return "HX_CTBYTES";
    case HX_OTHER: return "HX_OTHER";
    case HK_COERCE: return "HK_COERCE";
    case HK_REQCALL: return "HK_REQCALL";
    case HK_BORROW_CORE: return "HK_BORROW_CORE";
    case HK_DEREF_BI: return "HK_DEREF_BI";
    case HK_INDEX_BI: return "HK_INDEX_BI";
    case HK_VIEW: return "HK_VIEW";
    case HK_TEMP: return "HK_TEMP";
    case HK_FIELD_TUPLE: return "HK_FIELD_TUPLE";
    case HK_VARIANT: return "HK_VARIANT";
    case HK_CLOSURE_CORE: return "HK_CLOSURE_CORE";
    default: return NULL;
    }
}

void emit_unsupported_sec(Cw *w, const HirExpr *e, int kind, CwSec sec) {
    const char *name = expr_kind_name(kind);

    (void)e;
    if (!w)
        return;
    cw_include(w, "craft_trap.h", true);
    if (name != NULL)
        cw_printf(w, sec,
                  "/* E600-slice: unsupported construct %s (node kind %d) */ "
                  "(sc_trap(__FILE__, __LINE__, 0, SC_TRAP_UNREACHABLE), 0)",
                  name, kind);
    else
        cw_printf(w, sec,
                  "/* E600-slice: unsupported construct (node kind %d) */ "
                  "(sc_trap(__FILE__, __LINE__, 0, SC_TRAP_UNREACHABLE), 0)",
                  kind);
}

void emit_unsupported(Cw *w, const HirExpr *e, int kind) {
    emit_unsupported_sec(w, e, kind, CW_FUNCS);
}
