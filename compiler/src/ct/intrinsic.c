#include "ct_int.h"

#include <string.h>

#include "sema/modules.h"
#include "sema/sema.h"

/* Room for every prelude, target and meta intrinsic (the target module alone
 * registers 32 constants).  Overflow used to fail the registration silently. */
#define CT_INTRINSIC_MAX 256u
static CtIntrinsic table[CT_INTRINSIC_MAX];
static uint32_t ntable;

const CtIntrinsic *ct_intrinsic(const char *unit, const char *name) {
    for (uint32_t i = 0; i < ntable; i++)
        if (strcmp(table[i].unit, unit) == 0 && strcmp(table[i].name, name) == 0)
            return &table[i];
    return NULL;
}

int ct_register_intrinsic(const char *unit, const char *name, CtIntrinsicFn fn) {
    if (!unit || !name || !fn || ntable == CT_INTRINSIC_MAX)
        return -1;
    if (ct_intrinsic(unit, name))
        return -1;
    table[ntable].unit = unit;
    table[ntable].name = name;
    table[ntable].fn = fn;
    ntable++;
    return 0;
}

/* The registry key of a unit, derived from where it really lives rather than
 * from the search root it was found through.  A unit under the toolchain std
 * directory is `std/<basename>` (the spelling every registration uses): the
 * std tree's own fixtures reach it as `../../std/meta.craft`, a user outside the
 * tree as `-I <std-dir>` plus `include("meta.craft")`, and both must dispatch to
 * the same intrinsics.  A prelude unit is the "" key the builtins register
 * under.  NULL when the unit is not compiler-provided, in which case nothing
 * is derived and the caller falls back to the historical name-only search. */
static const char *unit_key(const HirUnit *u, char *buf, size_t cap) {
    const char *real, *base, *slash, *dirstart;
    size_t bl, dl;

    if (!u || !u->mod || !u->mod->real || !unit_in_std_dir(u))
        return NULL;
    real = u->mod->real;
    slash = strrchr(real, '/');
    base = slash ? slash + 1 : real;
    bl = strlen(base);
    if (bl > 6 && strcmp(base + bl - 6, ".craft") == 0)
        bl -= 6;
    if (!slash)
        return NULL;
    /* The directory that holds the file decides prelude versus std. */
    dirstart = slash;
    while (dirstart > real && dirstart[-1] != '/')
        dirstart--;
    dl = (size_t)(slash - dirstart);
    if (dl == 7 && strncmp(dirstart, "prelude", 7) == 0)
        return "";                          /* the key the builtins register under */
    if (bl + 5 > cap)
        return NULL;
    memcpy(buf, "std/", 4);
    memcpy(buf + 4, base, bl);
    buf[4 + bl] = 0;
    return buf;
}

/* The intrinsic NAME is registered under some unit, whatever the callee's
 * unit is.  Used only as a cheap filter before resolving a callee. */
const CtIntrinsic *ct_intrinsic_any(const char *name) {
    const CtIntrinsic *in;

    if (!name)
        return NULL;
    if ((in = ct_intrinsic("", name)) != NULL)
        return in;
    if ((in = ct_intrinsic("std/target", name)) != NULL)
        return in;
    return ct_intrinsic("std/meta", name);
}

/* The intrinsic NAME of the unit U, keyed by U's real path (see unit_key).  A
 * unit whose key derives but holds no such intrinsic still falls back to the
 * name-only search, so this is a strict generalisation of the previous
 * behaviour: a `std/meta.craft` reached as `std/meta.craft` answers exactly as
 * before. */
const CtIntrinsic *ct_intrinsic_for(const HirUnit *u, const char *name) {
    char key[64];
    const char *k = unit_key(u, key, sizeof key);
    const CtIntrinsic *in;

    if (!name)
        return NULL;
    if (k && (in = ct_intrinsic(k, name)) != NULL)
        return in;
    return ct_intrinsic_any(name);
}
