#include "from_hir.h"

#include <stdlib.h>

static const Type *prune_ty(const Type *t) {
    while (t && t->kind == TY_VAR && t->var && t->var->bound)
        t = t->var->bound;
    return t;
}

static void register_enum_decl(ProofCx *pcx, const HirDef *d, FromMode m, Pos at) {
    CEnumDecl ed;
    uint32_t i, j;

    if (!d || d->kind != DK_ENUM)
        return;
    if (core_find_enum(pcx->core, d->name))
        return;
    ed.name = d->name;
    ed.underlying = (d->as.en.underlying && d->as.en.underlying->ty)
                  ? tr_type(pcx, d->as.en.underlying->ty, m, d->name, at)
                  : 0;
    ed.nvariants = d->as.en.variants.n;
    ed.variants = ed.nvariants
                ? (CEnumVariant *)arena_alloc(pcx->ar, ed.nvariants * sizeof *ed.variants)
                : NULL;
    for (i = 0; i < ed.nvariants; i++) {
        const HirDef *vd = d->as.en.variants.v[i];
        ed.variants[i].name = vd ? vd->name : 0;
        ed.variants[i].disc = (vd && vd->as.variant.has_disc)
                            ? vd->as.variant.disc
                            : (vd ? (uint64_t)vd->as.variant.tag : (uint64_t)i);
        ed.variants[i].npayload = vd ? vd->as.variant.payload.n : 0;
        ed.variants[i].payload = ed.variants[i].npayload
                               ? (CId *)arena_alloc(pcx->ar, ed.variants[i].npayload * sizeof(CId))
                               : NULL;
        for (j = 0; j < ed.variants[i].npayload; j++) {
            const HirTy *pt = vd->as.variant.payload.v[j];
            ed.variants[i].payload[j] = (pt && pt->ty)
                                      ? tr_type(pcx, pt->ty, m, d->name, at)
                                      : core_ty_prim(pcx->core, CTY_UNIT);
        }
    }
    core_reg_enum(pcx->core, &ed);
}

static void register_struct_decl(ProofCx *pcx, const HirDef *d, FromMode m, Pos at) {
    CStructDecl sd;
    uint32_t i;

    if (!d || d->kind != DK_STRUCT)
        return;
    if (core_find_struct(pcx->core, d->name))
        return;
    sd.name = d->name;
    sd.nfields = d->as.agg.fields.n;
    sd.fields = sd.nfields
              ? (CStructField *)arena_alloc(pcx->ar, sd.nfields * sizeof *sd.fields)
              : NULL;
    for (i = 0; i < sd.nfields; i++) {
        const HirDef *fd = d->as.agg.fields.v[i];
        sd.fields[i].name = fd ? fd->name : 0;
        sd.fields[i].ty = (fd && fd->ty)
                        ? tr_type(pcx, fd->ty, m, d->name, at)
                        : core_ty_prim(pcx->core, CTY_UNIT);
    }
    core_reg_struct(pcx->core, &sd);
}

CId tr_type(ProofCx *pcx, const Type *t, FromMode m, Sym owner, Pos at) {
    Core *c = pcx->core;
    const Type *pt = prune_ty(t);
    uint32_t i;

    if (!pt || pt->kind == TY_ERR)
        return core_ty_prim(c, CTY_UNIT);
    if (!policy_check_type(pcx, pt, m, owner, at))
        return 0;

    switch ((TyKind)pt->kind) {
    case TY_PRIM:
        switch ((PrimKind)pt->prim) {
        case P_BOOL:     return core_ty_prim(c, CTY_BOOL);
        case P_CHAR:     return core_ty_prim(c, CTY_CHAR);
        case P_VOID:     return core_ty_prim(c, CTY_UNIT);
        case P_I8:       return core_ty_int(c, 8, true);
        case P_I16:      return core_ty_int(c, 16, true);
        case P_I32:      return core_ty_int(c, 32, true);
        case P_I64:      return core_ty_int(c, 64, true);
        case P_U8:       return core_ty_int(c, 8, false);
        case P_U16:      return core_ty_int(c, 16, false);
        case P_U32:      return core_ty_int(c, 32, false);
        case P_U64:      return core_ty_int(c, 64, false);
        case P_ISIZE:    return core_ty_int(c, pcx->tgt.isize_bits, true);
        case P_USIZE:    return core_ty_int(c, pcx->tgt.usize_bits, false);
        case P_C_CHAR:
        case P_C_SCHAR:  return core_ty_int(c, 8, true);
        case P_C_UCHAR:  return core_ty_int(c, 8, false);
        case P_C_SHORT:  return core_ty_int(c, pcx->tgt.cshort, true);
        case P_C_USHORT: return core_ty_int(c, pcx->tgt.cshort, false);
        case P_C_INT:    return core_ty_int(c, pcx->tgt.cint, true);
        case P_C_UINT:   return core_ty_int(c, pcx->tgt.cint, false);
        case P_C_LONG:   return core_ty_int(c, pcx->tgt.clong, true);
        case P_C_ULONG:  return core_ty_int(c, pcx->tgt.clong, false);
        case P_C_LLONG:  return core_ty_int(c, pcx->tgt.clonglong, true);
        case P_C_ULLONG: return core_ty_int(c, pcx->tgt.clonglong, false);
        case P_C_SSIZE:  return core_ty_int(c, pcx->tgt.isize_bits, true);
        default:         return 0;
        }
    case TY_STR:
        return core_ty_prim(c, CTY_STR);
    case TY_REF:
    case TY_MUT:
    case TY_CONST:
        /* Shared borrows of value data are transparent in Core (rules.md C.3). */
        return tr_type(pcx, pt->elem, m, owner, at);
    case TY_SLICE:
    case TY_SLICE_MUT: {
        CId el = tr_type(pcx, pt->elem, m, owner, at);
        return el ? core_ty_slice(c, el) : 0;
    }
    case TY_ARRAY: {
        CId el = tr_type(pcx, pt->elem, m, owner, at);
        uint64_t len = (pt->len && pt->len->k == CONST_VAL) ? pt->len->val : 0;
        return el ? core_ty_array(c, el, len) : 0;
    }
    case TY_TUPLE: {
        CId stack_el[16];
        CId *el = pt->n > 16 ? (CId *)xmalloc(pt->n * sizeof *el) : stack_el;
        CId res;
        for (i = 0; i < pt->n; i++) {
            el[i] = tr_type(pcx, pt->kids[i], m, owner, at);
            if (!el[i]) {
                if (el != stack_el) free(el);
                return 0;
            }
        }
        res = core_ty_tuple(c, el, pt->n);
        if (el != stack_el) free(el);
        return res;
    }
    case TY_ADT: {
        const HirDef *d = genh_canon_def((const HirDef *)pt->decl);
        CId stack_a[16];
        CId *a = pt->n > 16 ? (CId *)xmalloc(pt->n * sizeof *a) : stack_a;
        CId res;
        if (!d) {
            if (a != stack_a) free(a);
            return core_ty_prim(c, CTY_UNIT);
        }
        if (d->kind == DK_ENUM)
            register_enum_decl(pcx, d, m, at);
        else if (d->kind == DK_STRUCT)
            register_struct_decl(pcx, d, m, at);
        for (i = 0; i < pt->n; i++) {
            a[i] = tr_type(pcx, pt->kids[i], m, owner, at);
            if (!a[i]) {
                if (a != stack_a) free(a);
                return 0;
            }
        }
        res = (d->kind == DK_ENUM)
            ? core_ty_enum(c, d->name, a, pt->n)
            : core_ty_struct(c, d->name, a, pt->n);
        if (a != stack_a) free(a);
        return res;
    }
    case TY_PARAM: {
        const HirDef *pd = (const HirDef *)pt->decl;
        return core_ty_param(c, pd ? pd->name : 0, pt->idx);
    }
    case TY_FN: {
        CId stack_p[16];
        CId *ps = pt->n > 16 ? (CId *)xmalloc(pt->n * sizeof *ps) : stack_p;
        CId rt, res;
        for (i = 0; i < pt->n; i++) {
            ps[i] = tr_type(pcx, pt->kids[i], m, owner, at);
            if (!ps[i]) {
                if (ps != stack_p) free(ps);
                return 0;
            }
        }
        rt = tr_type(pcx, pt->elem, m, owner, at);
        res = rt ? core_ty_fn(c, ps, pt->n, rt) : 0;
        if (ps != stack_p) free(ps);
        return res;
    }
    default:
        return core_ty_prim(c, CTY_UNIT);
    }
}
