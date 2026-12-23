#define _POSIX_C_SOURCE 200809L
#include "prelude.h"

#include <string.h>
#include <unistd.h>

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
    "f32", "f64", "bool", "char", "str", "c_char", "c_schar", "c_uchar",
    "c_short", "c_ushort", "c_int", "c_uint", "c_long",
    "c_ulong", "c_longlong", "c_ulonglong", "c_size_t", "c_ssize_t", "c_ssize",
    "c_float",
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
    if (!n)
        return NULL;
    for (uint32_t i = 0; prims[i]; i++)
        if (strcmp(prims[i], n) == 0) {
            d = hdef_new(s, DK_PRIM, name, (Pos){ 0, 0 }, NULL);
            d->flags |= DF_PRELUDE;
            scope_declare(sc, d);
            return d;
        }
    /* Q202: contextual type constructors, never ordinary names in a scope.
       the three trait-object constructors are contextual too; ty_ctor.c
       routes a DK_CTOR named `dyn_*` to the generics stage's ctor_dyn hook (dynobj_ctor.c). */
    if (strcmp(n, "vec") == 0 || strcmp(n, "mask") == 0 ||
        strcmp(n, "gc") == 0 ||
        strcmp(n, "ref") == 0 || strcmp(n, "mut") == 0 ||
        strcmp(n, "own") == 0 || strcmp(n, "ptr") == 0 ||
        strcmp(n, "const") == 0 ||
        strcmp(n, "slice") == 0 || strcmp(n, "slice_mut") == 0 ||
        strcmp(n, "dyn_ref") == 0 || strcmp(n, "dyn_mut") == 0 ||
        strcmp(n, "dyn_own") == 0) {
        d = hdef_new(s, DK_CTOR, name, (Pos){ 0, 0 }, NULL);
        d->flags |= DF_PRELUDE;
        scope_declare(sc, d);
        return d;
    }
    /* The refinement categories of §3.2/§3.5 and the compile-time `type`
       name. They are types only in compile-time positions and are marked
       compile-time-only so a run-time use is E608, never a lowered type. */
    {
        static const char *const refine[] = {
            "type", "expr", "ident", "stmt", "decl", "item", "items", "pattern", "block", "prop", NULL
        };

        for (uint32_t k = 0; refine[k]; k++)
            if (strcmp(refine[k], n) == 0) {
                d = hdef_new(s, DK_STRUCT, name, (Pos){ 0, 0 }, NULL);
                d->flags |= DF_PRELUDE | DF_COMPTIME_ONLY;
                scope_declare(sc, d);
                return d;
            }
    }
    return NULL;
}

bool prelude_is_reserved(Sema *s, Sym name) {
    return prelude_reserved(s, name) == RS_ALWAYS;
}

static const char *const units[] = {
    "core.craft", "reqs.craft", "builtins.craft", "ints.craft", "floats.craft",
    "cmp.craft", "index.craft", "laws.craft", "c99.craft", NULL
};

/* Directory of the running binary. On Linux /proc/self/exe is authoritative
   even when argv[0] is a bare name found through PATH. */
static bool prelude_exe_dir(char *out, size_t cap) {
#ifdef __linux__
    ssize_t n = readlink("/proc/self/exe", out, cap - 1);

    if (n > 0 && (size_t)n < cap) {
        out[n] = 0;
        return true;
    }
#else
    (void)out;
    (void)cap;
#endif
    return false;
}

/* A candidate prelude directory is usable when it holds core.craft. */
static bool has_core(const char *dir) {
    char *p = (dir && *dir) ? fs_join(dir, "core.craft") : NULL;
    bool ok = p && fs_is_regular(p);

    free(p);
    return ok;
}

/* The toolchain layouts this compiler runs in: a source checkout (compiler/),
   an install prefix (share/craft or lib/craft) and $CRAFT_HOME. The directory
   of the running binary decides, so `craft` works from any cwd. */
static char *find_prelude_dir(Sema *s) {
    char exe[4096];
    const char *home;

    if (s->opts.std_dir) {
        char *parent = fs_dirname(s->opts.std_dir);
        char *d = fs_join(parent, "prelude");

        free(parent);
        if (has_core(d))
            return d;
        free(d);
    }
    home = getenv("CRAFT_HOME");
    if (home) {
        const char *const rel[] = { "compiler/prelude", "prelude",
                                    "share/craft/prelude", "lib/craft/prelude" };

        for (size_t i = 0; i < sizeof rel / sizeof rel[0]; i++) {
            char *d = fs_join(home, rel[i]);

            if (has_core(d))
                return d;
            free(d);
        }
    }
    if (prelude_exe_dir(exe, sizeof exe)) {
        char *bin = fs_dirname(exe);
        char *pfx = fs_dirname(bin);
        const char *const rel[] = { "prelude", "compiler/prelude",
                                    "share/craft/prelude", "lib/craft/prelude" };

        for (size_t i = 0; i < sizeof rel / sizeof rel[0]; i++) {
            char *d = fs_join(pfx, rel[i]);

            if (has_core(d)) {
                free(bin);
                free(pfx);
                return d;
            }
            free(d);
        }
        free(bin);
        free(pfx);
    }
    {
        const char *const rel[] = { "compiler/prelude", "prelude" };

        for (size_t i = 0; i < sizeof rel / sizeof rel[0]; i++) {
            if (has_core(rel[i])) {
                char *d = xmalloc(strlen(rel[i]) + 1);

                strcpy(d, rel[i]);
                return d;
            }
        }
    }
    {
        char *d = xmalloc(strlen("prelude") + 1);

        strcpy(d, "prelude");
        return d;
    }
}

bool prelude_sha256(Sema *s, char out[65]) {
    char *dir, *file, *text;
    size_t len = 0;
    bool ok = false;

    if (!out)
        return false;
    memset(out, '0', 64);
    out[64] = 0;
    if (!s)
        return false;
    dir = find_prelude_dir(s);
    file = fs_join(dir, "laws.craft");
    free(dir);
    if (!fs_is_regular(file)) {
        free(file);
        return false;
    }
    text = fs_read_all(file, &len);
    free(file);
    if (!text)
        return false;
    fs_sha256_hex(text, len, out);
    free(text);
    ok = true;
    return ok;
}


/* §4.3c: the four prelude variants are in scope unqualified everywhere, in
   expressions and patterns. They stay members of Option/Result as well, so
   both spellings resolve to the same declaration. A lazy DK_NONE stub from
   wk_get may already own the pointer; fill it in place to keep it stable. */
static void add_builtin_variants(Sema *s, HirDef *d) {
    static const char *const names[] = { "None", "Some", "Ok", "Err", NULL };
    HirScope *pre;

    if (!d || d->kind != DK_ENUM)
        return;
    pre = prelude_scope(s);
    for (uint32_t i = 0; i < d->as.en.variants.n; i++) {
        HirDef *v = d->as.en.variants.v[i];
        bool want = false;
        HirDef *old;

        if (!v || !v->name)
            continue;
        for (uint32_t k = 0; names[k]; k++)
            if (v->name == intern(s->in, names[k], strlen(names[k])))
                want = true;
        if (!want)
            continue;
        old = scope_member(pre, v->name);
        if (!old)
            scope_declare(pre, v);
        else if (old->kind == DK_NONE)
            *old = *v;                    /* keep the stub pointer stable */
    }
}

int prelude_load(Sema *s) {
    char *dir = NULL;
    int loaded = 0;

    if (!s)
        return 0;
    dir = find_prelude_dir(s);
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

                    for (uint32_t k = 0; k < m->exp->pub->n; k++) {
                        HirDef *d = m->exp->pub->v[k];

                        /* A method or associated function is reached through
                           its type (v.swap(i, j), u32.checked_add(a, b)) and
                           is not a prelude name, so it does not enter the
                           prelude scope (language §13.1 Q86/Q181): `Option.ok`
                           must not make a user `fn ok` E209, and the Q179
                           table declares `checked_add` once per integer type.
                           the generics stage's prelude/core.craft and prelude/ints.craft rely on
                           this. */
                        if (d && d->kind == DK_METHOD)
                            continue;
                        scope_declare(pre, d);
                        add_builtin_variants(s, d);
                    }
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
    "Option", "Some", "None", "Result", "Ok", "Err", "ErrFrom", "Copy", "Zeroable", "Drop",
    "PartialEq", "Eq", "PartialOrd", "Ord", "Iterator", "IntoIter", "Index", "IndexMut",
    "Deref", "DerefMut", "AsSlice", "Integer", "Send", "Sync", "Task", "Cancelled"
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
