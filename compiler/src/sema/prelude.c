#include "prelude.h"

#include <string.h>

#include "sema.h"
#include "scope.h"
#include "fsutil.h"
#include "modules.h"
#include "interface.h"
#include "resolve.h"

#include <stdlib.h>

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

static const char *const units[] = {
    "core.sc", "reqs.sc", "builtins.sc", "ints.sc", "floats.sc",
    "cmp.sc", "index.sc", "laws.sc", "c99.sc", NULL
};

int prelude_load(Sema *s) {
    char *dir = NULL;
    int loaded = 0;

    if (!s)
        return 0;
    if (s->opts.std_dir) {
        char *parent = fs_dirname(s->opts.std_dir);

        dir = fs_join(parent, "prelude");
        free(parent);
    } else if (fs_is_regular("compiler/prelude/core.sc")) {
        dir = xmalloc(strlen("compiler/prelude") + 1);
        strcpy(dir, "compiler/prelude");
    } else {
        dir = xmalloc(strlen("prelude") + 1);
        strcpy(dir, "prelude");
    }
    for (uint32_t i = 0; units[i]; i++) {
        char *path = fs_join(dir, units[i]);
        char *real;

        if (!fs_is_regular(path)) {
            free(path);
            continue;
        }
        real = fs_realpath(path);
        if (real) {
            ModFind f;
            Module *m;

            f.path = arena_strndup(s->arena, path, strlen(path));
            f.real = arena_strndup(s->arena, real, strlen(real));
            f.root = "prelude";
            f.rel = units[i];
            f.sys = true;
            m = modules_load(s, &f, (Pos){ 0, 0 });
            if (m) {
                m->provided = true;
                if (!m->loaded) {
                    (void)unit_process(s, m->unit);
                    m->loaded = true;
                }
                if (m->exp) {
                    HirScope *pre = prelude_scope(s);

                    for (uint32_t k = 0; k < m->exp->pub->n; k++)
                        scope_declare(pre, m->exp->pub->v[k]);
                }
                loaded++;
            }
            free(real);
        }
        free(path);
    }
    free(dir);
    return loaded;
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
