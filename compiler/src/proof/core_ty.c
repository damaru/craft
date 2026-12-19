#include "core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Pos no_pos(void) {
    Pos p = { 0, 0 };
    return p;
}

CId core_ty_prim(Core *c, CTyKind tk) {
    return core_mk(c, CK_TYPE, (CId)tk, OP_NONE, 0, 0, NULL, 0, no_pos());
}

CId core_ty_int(Core *c, unsigned bits, bool sgn) {
    uint64_t enc = (uint64_t)(bits & 0xffu) | (sgn ? UINT64_C(0x100) : 0);
    return core_mk(c, CK_TYPE, (CId)CTY_INT, OP_NONE, enc, 0, NULL, 0, no_pos());
}

CId core_ty_array(Core *c, CId elem, uint64_t len) {
    return core_mk(c, CK_TYPE, (CId)CTY_ARRAY, OP_NONE, len, 0, &elem, 1, no_pos());
}

CId core_ty_slice(Core *c, CId elem) {
    return core_mk(c, CK_TYPE, (CId)CTY_SLICE, OP_NONE, 0, 0, &elem, 1, no_pos());
}

CId core_ty_tuple(Core *c, const CId *elems, uint32_t n) {
    return core_mk(c, CK_TYPE, (CId)CTY_TUPLE, OP_NONE, 0, 0, elems, n, no_pos());
}

CId core_ty_struct(Core *c, Sym name, const CId *targs, uint32_t n) {
    return core_mk(c, CK_TYPE, (CId)CTY_STRUCT, OP_NONE, 0, name, targs, n, no_pos());
}

CId core_ty_enum(Core *c, Sym name, const CId *targs, uint32_t n) {
    return core_mk(c, CK_TYPE, (CId)CTY_ENUM, OP_NONE, 0, name, targs, n, no_pos());
}

CId core_ty_param(Core *c, Sym name, uint32_t idx) {
    return core_mk(c, CK_TYPE, (CId)CTY_PARAM, OP_NONE, idx, name, NULL, 0, no_pos());
}

CId core_ty_fn(Core *c, const CId *params, uint32_t np, CId ret) {
    CId stack_kids[16];
    CId *kids = stack_kids;
    uint32_t i;
    CId res;

    if (np + 1 > 16)
        kids = (CId *)xmalloc((np + 1) * sizeof *kids);
    for (i = 0; i < np; i++)
        kids[i] = params[i];
    kids[np] = ret;
    res = core_mk(c, CK_TYPE, (CId)CTY_FN, OP_NONE, 0, 0, kids, np + 1, no_pos());
    if (kids != stack_kids)
        free(kids);
    return res;
}

CTyKind core_ty_kind(const Core *c, CId ty) {
    const CNode *nd = core_get(c, ty);

    if (!nd || nd->k != CK_TYPE)
        return CTY_NONE;
    return (CTyKind)nd->ty;
}

bool core_ty_is_int(const Core *c, CId ty, unsigned *bits, bool *sgn) {
    const CNode *nd = core_get(c, ty);

    if (!nd || nd->k != CK_TYPE || (CTyKind)nd->ty != CTY_INT)
        return false;
    if (bits)
        *bits = (unsigned)(nd->lit & 0xffu);
    if (sgn)
        *sgn = (nd->lit & UINT64_C(0x100)) != 0;
    return true;
}

size_t core_ty_text(const Core *c, CId ty, char *buf, size_t cap) {
    const CNode *nd = core_get(c, ty);
    int n = 0;

    if (!buf || cap == 0)
        return 0;
    if (!nd || nd->k != CK_TYPE) {
        n = snprintf(buf, cap, "<err>");
        return n > 0 ? (size_t)n : 0;
    }
    switch ((CTyKind)nd->ty) {
    case CTY_BOOL: n = snprintf(buf, cap, "bool"); break;
    case CTY_CHAR: n = snprintf(buf, cap, "char"); break;
    case CTY_UNIT: n = snprintf(buf, cap, "unit"); break;
    case CTY_STR:  n = snprintf(buf, cap, "str"); break;
    case CTY_PROP: n = snprintf(buf, cap, "prop"); break;
    case CTY_INT: {
        unsigned bits = (unsigned)(nd->lit & 0xffu);
        bool sgn = (nd->lit & UINT64_C(0x100)) != 0;
        n = snprintf(buf, cap, "%c%u", sgn ? 'i' : 'u', bits);
        break;
    }
    case CTY_ARRAY: {
        char inner[128];
        core_ty_text(c, nd->n ? nd->kid[0] : 0, inner, sizeof inner);
        n = snprintf(buf, cap, "[%llu]%s", (unsigned long long)nd->lit, inner);
        break;
    }
    case CTY_SLICE: {
        char inner[128];
        core_ty_text(c, nd->n ? nd->kid[0] : 0, inner, sizeof inner);
        n = snprintf(buf, cap, "[]%s", inner);
        break;
    }
    case CTY_STRUCT:
    case CTY_ENUM:
    case CTY_PARAM: {
        const char *nm = nd->name ? intern_str(core_interner((Core *)c), nd->name, NULL) : "_";
        n = snprintf(buf, cap, "%s", nm ? nm : "_");
        break;
    }
    case CTY_TUPLE:
        n = snprintf(buf, cap, "(tuple:%u)", nd->n);
        break;
    case CTY_FN:
        n = snprintf(buf, cap, "(fn:%u)", nd->n > 0 ? nd->n - 1 : 0);
        break;
    default:
        n = snprintf(buf, cap, "<ty>");
        break;
    }
    return n > 0 ? (size_t)n : 0;
}
