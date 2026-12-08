#include "prelude.h"

#include <string.h>

#include "sema.h"
#include "scope.h"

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

    if (d)
        return d;
    for (uint32_t i = 0; prims[i]; i++)
        if (strcmp(prims[i], intern_str(s->in, name, NULL)) == 0) {
            d = hdef_new(s, DK_PRIM, name, (Pos){ 0, 0 }, NULL);
            d->flags |= DF_PRELUDE;
            scope_declare(sc, d);
            return d;
        }
    return NULL;
}

bool prelude_is_reserved(Sema *s, Sym name) {
    return prelude_prim(s, name) != NULL;
}

int prelude_load(Sema *s) {
    (void)s;
    return 0;
}

HirDef *wk_get(Sema *s, WkId id) {
    (void)s;
    (void)id;
    return NULL;
}
