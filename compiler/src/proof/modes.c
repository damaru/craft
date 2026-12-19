#include "modes.h"

#include <string.h>

const ModeOps mode_ops[MD_COUNT] = {
    { MD_PROOF,   "proof",   mode_run_proof   },
    { MD_TEST,    "test",    mode_run_test    },
    { MD_ASSUME,  "assume",  mode_run_assume  },
    { MD_AXIOM,   "axiom",   mode_run_axiom   },
    { MD_CHECK,   "check",   mode_run_check   },
    { MD_STATIC,  "static",  mode_run_static  },
    { MD_RUNTIME, "runtime", mode_run_runtime },
};

GateLevel status_level(Status st) {
    switch (st) {
    case ST_PROVED:
        return GL_PROVED_STRICT;
    case ST_PROVED_PRELUDE:
    case ST_AXIOM:
        return GL_PROVED;
    case ST_PROVED_ASSUMING:
        return GL_PROVED;
    case ST_TESTED:
    case ST_RUNTIME:
    case ST_CHECKED_BY:
        return GL_TESTED;
    case ST_ASSUMED:
        return GL_ASSUMED;
    case ST_OPEN:
    case ST_FAILED:
    default:
        return GL_NONE;
    }
}

GateLevel obl_level(const Obl *o) {
    GateLevel lv;
    uint32_t i;

    if (!o)
        return GL_NONE;
    lv = status_level(o->st);
    if (lv == GL_NONE)
        return GL_NONE;
    for (i = 0; i < o->deps.n; i++) {
        GateLevel dl = status_level(o->deps.v[i].st);

        if (o->deps.v[i].kind == AS_PRELUDE)
            dl = GL_PROVED; /* accepted by --require=proved, rejected by proved-strict */
        else if (o->deps.v[i].kind == AS_TERMINATION || o->deps.v[i].kind == AS_ASSUMED)
            dl = GL_ASSUMED;
        else if (o->deps.v[i].kind == AS_OPEN)
            dl = GL_NONE;
        if (dl < lv)
            lv = dl;
    }
    return lv;
}

const char *status_name(Status st) {
    switch (st) {
    case ST_PROVED:          return "proved";
    case ST_PROVED_PRELUDE:  return "proved (prelude axioms)";
    case ST_PROVED_ASSUMING: return "proved assuming";
    case ST_TESTED:          return "tested";
    case ST_ASSUMED:         return "assumed";
    case ST_AXIOM:           return "axiom";
    case ST_CHECKED_BY:      return "checked by";
    case ST_RUNTIME:         return "checked at run time";
    case ST_OPEN:            return "open";
    case ST_FAILED:          return "failed";
    default:                 return "unknown";
    }
}

const char *mode_name(Mode m) {
    if ((unsigned)m < (unsigned)MD_COUNT)
        return mode_ops[m].name;
    return "unknown";
}

static int assume_cmp(const Assume *a, const Assume *b) {
    if (a->kind != b->kind)
        return (int)a->kind - (int)b->kind;
    if (a->name != b->name)
        return a->name < b->name ? -1 : 1;
    if (a->detail && b->detail)
        return strcmp(a->detail, b->detail);
    if (a->detail != b->detail)
        return a->detail ? 1 : -1;
    return 0;
}

void assume_add(Arena *a, AssumeSet *set, Assume item) {
    uint32_t i, pos;

    if (!set)
        return;
    for (i = 0; i < set->n; i++) {
        int c = assume_cmp(&set->v[i], &item);

        if (c == 0)
            return;
        if (c > 0)
            break;
    }
    pos = i;
    if (set->n == set->cap) {
        uint32_t ncap = set->cap ? set->cap * 2 : 4;
        Assume *nv = (Assume *)arena_alloc(a, ncap * sizeof *nv);

        if (set->n)
            memcpy(nv, set->v, set->n * sizeof *nv);
        set->v = nv;
        set->cap = ncap;
    }
    if (pos < set->n)
        memmove(&set->v[pos + 1], &set->v[pos], (set->n - pos) * sizeof *set->v);
    set->v[pos] = item;
    set->n++;
}

void assume_union(Arena *a, AssumeSet *dst, const AssumeSet *src) {
    uint32_t i;

    if (!dst || !src)
        return;
    for (i = 0; i < src->n; i++)
        assume_add(a, dst, src->v[i]);
}
