#include "prelude.h"

#include <string.h>

#include "sema.h"
#include "scope.h"

static const char *const rs_always[] = {
    "f16", "bf16", "i128", "u128", "half", "svec", "simd", "lane", "shuffle",
    "held", "restrict", "space", "constant", "private", NULL
};
static const char *const rs_typepos[] = { "shared", "global", "select", NULL };
static const char *const rs_pragma[] = {
    "inline", "noinline", "cold", "hot", "section", "naked", "interrupt",
    "weak", "used", "vectorize", NULL
};

static bool in_list(const char *const *list, const char *n) {
    for (uint32_t i = 0; list[i]; i++)
        if (strcmp(list[i], n) == 0)
            return true;
    return false;
}

ReservedClass prelude_reserved(Sema *s, Sym name) {
    const char *n = intern_str(s->in, name, NULL);

    if (in_list(rs_always, n))
        return RS_ALWAYS;
    if (in_list(rs_typepos, n))
        return RS_TYPEPOS;
    if (in_list(rs_pragma, n))
        return RS_PRAGMA;
    return RS_NONE;
}

static const char *const prims[] = {
    "i8", "i16", "i32", "i64", "isize", "u8", "u16", "u32", "u64", "usize",
    "f32", "f64", "bool", "char", "str", "c_char", "c_int", "c_uint", "c_long",
    "c_ulong", "c_longlong", "c_ulonglong", "c_size_t", "c_ssize_t", "c_float",
    "c_double", "void", NULL
};

HirScope *prelude_scope(Sema *s) {
    if (!s->prelude)
        s->prelude = scope_new(s, NULL, 0);
    return s->prelude;
}

HirDef *prelude_prim(Sema *s, Sym name) {
    HirScope *sc = prelude_scope(s);
    HirDef *d = scope_member(sc, name);
    const char *n;

    if (d)
        return d;
    n = intern_str(s->in, name, NULL);
    for (uint32_t i = 0; prims[i]; i++)
        if (strcmp(prims[i], n) == 0) {
            d = hdef_new(s, DK_PRIM, name, (Pos){ 0, 0 }, NULL);
            d->flags |= DF_PRELUDE;
            scope_declare(sc, d);
            return d;
        }
    /* Q202: contextual type constructors, never ordinary names in a scope. */
    if (strcmp(n, "vec") == 0 || strcmp(n, "mask") == 0) {
        d = hdef_new(s, DK_CTOR, name, (Pos){ 0, 0 }, NULL);
        d->flags |= DF_PRELUDE;
        scope_declare(sc, d);
        return d;
    }
    return NULL;
}

bool prelude_is_reserved(Sema *s, Sym name) {
    return prelude_reserved(s, name) == RS_ALWAYS;
}

int prelude_load(Sema *s) {
    (void)s;
    return 0;
}

static const char *const wk_names[WK_COUNT] = {
    "Option", "Some", "None", "Result", "Ok", "Err", "ErrorFrom", "Copy", "Zeroable", "Drop",
    "PartialEq", "Eq", "PartialOrd", "Ord", "Iterator", "IntoIterator", "Index", "IndexMut",
    "Deref", "DerefMut", "AsSlice", "Hash", "Integer", "Send", "Sync", "Task", "Cancelled"
};

HirDef *wk_get(Sema *s, WkId id) {
    HirScope *sc;
    HirDef *d;
    Sym name;

    if (id < 0 || id >= WK_COUNT)
        return NULL;
    sc = prelude_scope(s);
    name = intern(s->in, wk_names[id], strlen(wk_names[id]));
    d = scope_member(sc, name);
    if (d)
        return d;
    d = hdef_new(s, DK_NONE, name, (Pos){ 0, 0 }, NULL);
    d->flags |= DF_PRELUDE;
    scope_declare(sc, d);
    return d;
}
