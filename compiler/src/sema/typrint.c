#include "sema/types.h"

#include <string.h>

#include "strbuf.h"

/* typeck A06: the canonical constructor form used by diagnostics (Requirement 5).
   `[]T` is the canonical spelling of a shared slice and `^[]T` of an exclusive
   one; `[N]T` is an array. A neutral const term is printed from the normal
   form kept by cterm_arith.c. */

static int64_t const_val(uint64_t v) {
    int64_t x;

    memcpy(&x, &v, sizeof x);
    return x;
}

static void print_region(Sb *b, const TyCtx *tc, const Region *r) {
    if (!r) {
        sb_putc(b, '_');
        return;
    }
    switch (r->k) {
    case RG_ELIDED:
        sb_putc(b, '_');
        break;
    case RG_STATIC:
        sb_puts(b, "static");
        break;
    case RG_NAMED: {
        const char *s = tyctx_sym_str(tc, r->name);
        if (s && *s)
            sb_puts(b, s);
        else
            sb_printf(b, "#%u", r->idx);
        break;
    }
    case RG_INFER:
        sb_printf(b, "?%u", r->idx);
        break;
    }
}

static void print_const(Sb *b, const TyCtx *tc, const ConstTerm *t) {
    if (!t) {
        sb_putc(b, '_');
        return;
    }
    switch (t->k) {
    case CONST_VAL:
        sb_printf(b, "%lld", (long long)const_val(t->val));
        break;
    case CONST_PARAM:
        sb_puts(b, tyctx_param_name(tc, t->decl, t->idx));
        break;
    case CONST_NEUTRAL: {
        const char *s = cterm_neutral_str(tc, t);
        if (s)
            sb_puts(b, s);
        else
            sb_printf(b, "#%llx", (unsigned long long)t->nf_hash);
        break;
    }
    case CONST_VAR:
        sb_printf(b, "_%llu", (unsigned long long)t->val);
        break;
    }
}

static void print_ty(Sb *b, const TyCtx *tc, const Type *t);

static void print_list(Sb *b, const TyCtx *tc, const Type *const *ts, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        if (i)
            sb_puts(b, ", ");
        print_ty(b, tc, ts[i]);
    }
}

static void print_adt(Sb *b, const TyCtx *tc, const Type *t) {
    const TyHost *h = (t->decl && tc) ? tyctx_host(tc) : NULL;
    const char *s = h && h->name ? tyctx_sym_str(tc, h->name(h->self, t->decl)) : "";
    uint32_t narg = t->n + t->nrg + t->nct;
    uint32_t k = 0;

    sb_puts(b, (s && *s) ? s : "<adt>");
    if (!narg)
        return;
    sb_putc(b, '(');
    for (uint32_t i = 0; i < t->n; i++) {
        if (k++)
            sb_puts(b, ", ");
        print_ty(b, tc, t->kids[i]);
    }
    for (uint32_t i = 0; i < t->nrg; i++) {
        if (k++)
            sb_puts(b, ", ");
        print_region(b, tc, t->rgs[i]);
    }
    for (uint32_t i = 0; i < t->nct; i++) {
        if (k++)
            sb_puts(b, ", ");
        print_const(b, tc, t->cargs[i]);
    }
    sb_putc(b, ')');
}

static void print_dyn(Sb *b, const TyCtx *tc, const Type *t) {
    static const char *const names[] = { "dyn_ref", "dyn_mut", "dyn_own" };
    unsigned dk = t->aux & 3;
    const TyHost *h = (t->decl && tc) ? tyctx_host(tc) : NULL;
    const char *s = h && h->name ? tyctx_sym_str(tc, h->name(h->self, t->decl)) : "";
    uint8_t bounds = (uint8_t)(t->aux >> 2);

    sb_puts(b, dk < 3 ? names[dk] : "dyn");
    sb_putc(b, '(');
    print_region(b, tc, t->rg);
    sb_puts(b, ", ");
    sb_puts(b, (s && *s) ? s : "<req>");
    if (t->n) {
        sb_putc(b, '(');
        print_list(b, tc, t->kids, t->n);
        sb_putc(b, ')');
    }
    if (bounds & DB_SEND)
        sb_puts(b, " + Send");
    if (bounds & DB_SYNC)
        sb_puts(b, " + Sync");
    sb_putc(b, ')');
}

static void print_ty(Sb *b, const TyCtx *tc, const Type *t) {
    if (!t) {
        sb_puts(b, "<null>");
        return;
    }
    switch (t->kind) {
    case TY_ERR:
        sb_puts(b, "<error>");
        break;
    case TY_PRIM:
        sb_puts(b, prim_name((PrimKind)t->prim));
        break;
    case TY_STR:
        sb_puts(b, "str(");
        print_region(b, tc, t->rg);
        sb_putc(b, ')');
        break;
    case TY_PTR:
        sb_puts(b, "ptr(");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_CONST:
        sb_puts(b, "const(");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_OWN:
        sb_puts(b, "own(");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_GC:
        sb_puts(b, "gc(");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_REF:
        sb_puts(b, "ref(");
        print_region(b, tc, t->rg);
        sb_puts(b, ", ");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_MUT:
        sb_puts(b, "mut(");
        print_region(b, tc, t->rg);
        sb_puts(b, ", ");
        print_ty(b, tc, t->elem);
        sb_putc(b, ')');
        break;
    case TY_SLICE:
        sb_puts(b, "[]");
        print_ty(b, tc, t->elem);
        break;
    case TY_SLICE_MUT:
        sb_puts(b, "^[]");
        print_ty(b, tc, t->elem);
        break;
    case TY_ARRAY:
        sb_putc(b, '[');
        print_const(b, tc, t->len);
        sb_putc(b, ']');
        print_ty(b, tc, t->elem);
        break;
    case TY_TUPLE:
        sb_putc(b, '(');
        print_list(b, tc, t->kids, t->n);
        sb_putc(b, ')');
        break;
    case TY_FN:
        sb_putc(b, '(');
        print_list(b, tc, t->kids, t->n);
        if (t->aux & FN_VARIADIC)
            sb_puts(b, t->n ? ", ..." : "...");
        sb_puts(b, ") -> ");
        print_ty(b, tc, t->elem);
        break;
    case TY_ADT:
        print_adt(b, tc, t);
        break;
    case TY_DYN:
        print_dyn(b, tc, t);
        break;
    case TY_PARAM:
        sb_puts(b, tyctx_param_name(tc, t->decl, t->idx));
        break;
    case TY_VEC:
        sb_puts(b, "vec(");
        print_ty(b, tc, t->elem);
        sb_puts(b, ", ");
        print_const(b, tc, t->len);
        sb_putc(b, ')');
        break;
    case TY_MASK:
        sb_puts(b, "mask(");
        print_const(b, tc, t->len);
        sb_putc(b, ')');
        break;
    case TY_VAR:
        sb_printf(b, "?%u", t->var ? t->var->id : t->id);
        break;
    default:
        sb_puts(b, ty_kind_name((TyKind)t->kind));
        break;
    }
}

void ty_fmt(const TyCtx *tc, const Type *t, FILE *out) {
    Sb b;

    sb_init(&b);
    print_ty(&b, tc, t);
    fputs(sb_str(&b), out);
    sb_free(&b);
}

size_t ty_str_buf(const TyCtx *tc, const Type *t, char *buf, size_t n) {
    Sb b;
    size_t len;

    sb_init(&b);
    print_ty(&b, tc, t);
    len = sb_len(&b);
    if (buf && n) {
        size_t k = len < n - 1 ? len : n - 1;
        memcpy(buf, sb_str(&b), k);
        buf[k] = '\0';
    }
    sb_free(&b);
    return len;
}
