#include "resolve.h"

#include <string.h>

#include "sema.h"
#include "scope.h"
#include "ast_view.h"
#include "dropck.h"

typedef enum { P_FILE, P_FN, P_FN_VALUE, P_AGG, P_SAT, P_ANY_ITEM } PPlace;

typedef struct PragmaRow {
    const char *name;
    PPlace place;
    uint32_t attr;              /* PA_* for item pragmas, 0 for file pragmas */
    int file_effect;            /* 1 dynamic, 2 fp */
} PragmaRow;

static const PragmaRow rows[] = {
    { "dynamic",     P_FILE,    0, 1 },
    { "fp",          P_FILE,    0, 2 },
    { "comptime_float", P_FILE, 0, 3 },
    { "no_restrict", P_FN,      PA_NO_RESTRICT, 0 },
    { "target_features", P_FN,  0, 0 },              /* features list, handled by name */
    { "inline",      P_FN,      PA_INLINE, 0 },
    { "noinline",    P_FN,      PA_NOINLINE, 0 },
    { "cold",        P_FN,      PA_COLD, 0 },
    { "hot",         P_FN,      PA_HOT, 0 },
    { "naked",       P_FN,      PA_NAKED, 0 },
    { "interrupt",   P_FN,      PA_INTERRUPT, 0 },
    { "section",     P_FN_VALUE, 0, 0 },
    /* Aggregate pragmas (Q201): they set PR_* bits on the declaration so
       adt_host and the layout layer can read them. */
    { "packed",      P_AGG,     PR_PACKED, 0 },
    { "align",       P_AGG,     PR_ALIGN, 0 },
    { "non_exhaustive", P_AGG,  PR_NON_EXHAUSTIVE, 0 },
    { "no_copy",     P_AGG,     PR_NO_COPY, 0 },
    { "must_consume", P_AGG,    PR_MUST_CONSUME, 0 },
    { "may_dangle",  P_SAT,     0, 0 },
    { "comptime_type_args", P_AGG, PR_COMPTIME_TYPE_ARGS, 0 },
    { "weak",        P_FN_VALUE, PA_WEAK, 0 },
    { "used",        P_FN_VALUE, PA_USED, 0 },
    { NULL, 0, 0, 0 }
};

/* pragma(NAME) sets .name; pragma(NAME(args)) is parsed as a call, so the
 * name and its arguments are recovered from the callee. */
static Sym pragma_name(const Node *p) {
    if (p->name)
        return p->name;
    if (p->list.n == 1 && p->list.v[0]->kind == NK_CALL && p->list.v[0]->a &&
        p->list.v[0]->a->kind == NK_IDENT)
        return p->list.v[0]->a->name;
    return 0;
}

static NodeList pragma_args(const Node *p) {
    NodeList none = { NULL, 0 };

    if (p->name)
        return none;                              /* pragma(NAME): no arguments */
    if (p->list.n == 1 && p->list.v[0]->kind == NK_CALL)
        return p->list.v[0]->list;
    return none;
}

static const PragmaRow *find_row(Sema *s, Sym name) {
    const char *n = intern_str(s->in, name, NULL);

    for (uint32_t i = 0; rows[i].name; i++)
        if (strcmp(rows[i].name, n) == 0)
            return &rows[i];
    return NULL;
}

static bool is_reserved_pragma(Sema *s, Sym name) {
    const char *n = intern_str(s->in, name, NULL);

    return strcmp(n, "vectorize") == 0 || strcmp(n, "restrict") == 0;
}

static const char *arg_string(Sema *s, const Node *a) {
    if (!a)
        return NULL;
    if (a->kind == NK_STRING)
        return intern_str(s->in, a->name, NULL);
    if (a->kind == NK_BARE_PATH)
        return intern_str(s->in, a->name, NULL);
    if (a->kind == NK_IDENT)
        return intern_str(s->in, a->name, NULL);
    return NULL;
}

static void bad_args(Sema *s, Sym name, const Node *p) {
    sema_diag(s, SEV_ERROR, 208, node_pos(p), 0, "wrong arguments for '%s'",
              intern_str(s->in, name, NULL));
}

/* HirUnit.pragmas records the file pragmas a unit has already applied so a
   repeated one is E207: §3.1, "A pragma written twice for one target is an
   error", and the target of a file pragma is the file.  PR_DYNAMIC is the
   file-pragma bit the interface writer already knows; `fp` has no PR_* of its
   own in hir.h, so it keeps its bit here rather than in that enum. */
enum { PF_DYNAMIC = PR_DYNAMIC, PF_FP = 1u << 8 };

static bool file_pragma_once(Sema *s, HirUnit *u, const Node *p, Sym name,
                             uint32_t bit) {
    if (u->pragmas & bit) {
        sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                  intern_str(s->in, name, NULL));
        return false;
    }
    u->pragmas |= bit;
    return true;
}

int pragma_file(Sema *s, HirUnit *u, const Node *p) {
    const PragmaRow *row;
    Sym name;

    if (!p || p->kind != NK_PRAGMA)
        return 0;
    name = pragma_name(p);
    if (!name) {
        sema_diag(s, SEV_ERROR, 205, node_pos(p), 0, "malformed pragma");
        return 1;
    }
    if (is_reserved_pragma(s, name)) {
        sema_diag(s, SEV_ERROR, 205, node_pos(p), 0, "reserved pragma '%s'",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    row = find_row(s, name);
    if (!row) {
        sema_diag(s, SEV_ERROR, 208, node_pos(p), 0, "unknown pragma '%s'",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    if (row->place != P_FILE) {
        sema_diag(s, SEV_ERROR, 206, node_pos(p), 0, "'%s' is not a file pragma",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    if (row->file_effect == 1) {
        if (pragma_args(p).n) {
            bad_args(s, name, p);
            return 1;
        }
        if (!file_pragma_once(s, u, p, name, PF_DYNAMIC))
            return 1;
        u->dynamic = true;
        return 0;
    }
    if (row->file_effect == 3) {
        if (pragma_args(p).n) {
            bad_args(s, name, p);
            return 1;
        }
        u->comptime_float = true;
        return 0;
    }
    if (row->file_effect == 2) {
        NodeList args = pragma_args(p);
        const char *mode = args.n == 1 ? arg_string(s, args.v[0]) : NULL;
        int fp_mode;

        if (!mode) {
            bad_args(s, name, p);
            return 1;
        }
        if (strcmp(mode, "contract") == 0)
            fp_mode = FPM_CONTRACT;
        else if (strcmp(mode, "reassoc") == 0)
            fp_mode = FPM_REASSOC;
        else if (strcmp(mode, "strict") == 0)
            fp_mode = FPM_STRICT;
        else {
            bad_args(s, name, p);
            return 1;
        }
        if (!file_pragma_once(s, u, p, name, PF_FP))
            return 1;
        u->fp_mode = fp_mode;
        return 0;
    }
    return 0;
}

int pragma_item(Sema *s, HirDef *d, const Node *p) {
    const PragmaRow *row;
    Sym name;

    /* SM-H7a: `pragma_name` used to run before this guard, so a NULL pragma
       node was dereferenced before it was checked.  The only caller passes an
       AST pragma node, so the guard is defensive, but it has to come first. */
    if (!p || p->kind != NK_PRAGMA)
        return 0;
    name = pragma_name(p);
    if (!name) {
        sema_diag(s, SEV_ERROR, 205, node_pos(p), 0, "malformed pragma");
        return 1;
    }
    if (is_reserved_pragma(s, name)) {
        sema_diag(s, SEV_ERROR, 205, node_pos(p), 0, "reserved pragma '%s'",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    row = find_row(s, name);
    if (!row) {
        sema_diag(s, SEV_ERROR, 208, node_pos(p), 0, "unknown pragma '%s'",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    if (row->place == P_FILE) {
        sema_diag(s, SEV_ERROR, 206, node_pos(p), 0, "'%s' is a file pragma",
                  intern_str(s->in, name, NULL));
        return 1;
    }
    /* SM-H7c: the attribute, section and target_features paths below use `d`
       with no NULL guard.  Reaching them with no def is not possible today
       (the only caller has one), but the checks above do not need one, so stop
       here instead of dereferencing nothing. */
    if (!d)
        return 0;
    {
        bool fn = d->kind == DK_FN || d->kind == DK_CTFN || d->kind == DK_METHOD ||
                  d->kind == DK_FOREIGN_FN;
        bool value = d->kind == DK_FN || d->kind == DK_VAR || d->kind == DK_CONST;

        if ((row->place == P_FN && !fn) || (row->place == P_FN_VALUE && !value)) {
            sema_diag(s, SEV_ERROR, 206, node_pos(p), 0, "'%s' does not apply here",
                      intern_str(s->in, name, NULL));
            return 1;
        }
    }
    if (row->place == P_SAT) {
        /* ISS-705 (Q192/Q207): pragma(may_dangle(P, ...)) applies only to an
           `unsafe satisfy` of `Drop` and names type parameters of that
           satisfaction that appear in no `where` constraint of it. */
        const Node *sn = d->ast;
        NodeList args = pragma_args(p);
        uint32_t k;

        if (d->kind != DK_SATISFY) {
            sema_diag(s, SEV_ERROR, 206, node_pos(p), 0, "'%s' does not apply here",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        if (!dropck_is_drop_sat(s, d)) {
            sema_diag(s, SEV_ERROR, 505, node_pos(p), 0,
                      "'may_dangle' applies only to a Drop satisfaction");
            return 1;
        }
        if (!sn || sn->kind != NK_SATISFY || !(sn->flags & NF_UNSAFE)) {
            sema_diag(s, SEV_ERROR, 505, node_pos(p), 0,
                      "'may_dangle' requires an 'unsafe satisfy'");
            return 1;
        }
        if (d->as.sat.may_dangle) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        if (!args.n) {
            sema_diag(s, SEV_ERROR, 505, node_pos(p), 0,
                      "'may_dangle' needs at least one type parameter");
            return 1;
        }
        for (k = 0; k < args.n; k++) {
            const Node *a = args.v[k];
            int idx;

            if (!a || a->kind != NK_IDENT) {
                sema_diag(s, SEV_ERROR, 505, node_pos(a ? a : p), 0,
                          "'may_dangle' arguments must name type parameters");
                return 1;
            }
            idx = dropck_may_dangle_param(s, d, a->name);
            if (idx == DROPCK_NOT_PARAM) {
                sema_diag(s, SEV_ERROR, 505, node_pos(a), 0,
                          "'may_dangle' parameter '%s' is not a parameter of this satisfaction",
                          intern_str(s->in, a->name, NULL));
                return 1;
            }
            if (idx == DROPCK_NOT_TYPE) {
                sema_diag(s, SEV_ERROR, 505, node_pos(a), 0,
                          "'may_dangle' parameter '%s' is not a type parameter",
                          intern_str(s->in, a->name, NULL));
                return 1;
            }
            if (idx == DROPCK_IN_WHERE) {
                sema_diag(s, SEV_ERROR, 505, node_pos(a), 0,
                          "'may_dangle' parameter '%s' appears in this satisfaction's `where` clause",
                          intern_str(s->in, a->name, NULL));
                return 1;
            }
            if (idx >= 32) {
                sema_diag(s, SEV_ERROR, 505, node_pos(a), 0,
                          "'may_dangle' parameter index is too large");
                return 1;
            }
            d->as.sat.may_dangle |= 1u << (uint32_t)idx;
        }
        return 0;
    }
    if (row->place == P_AGG) {
        uint32_t *prag;
        uint64_t *alignp = NULL;
        NodeList args = pragma_args(p);
        uint64_t align = 0;

        if (d->kind == DK_STRUCT || d->kind == DK_UNION) {
            prag = &d->as.agg.pragmas;
            alignp = &d->as.agg.align;
        } else if (d->kind == DK_ENUM) {
            prag = &d->as.en.pragmas;
        } else {
            sema_diag(s, SEV_ERROR, 206, node_pos(p), 0, "'%s' does not apply here",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        if (row->attr == PR_ALIGN) {
            /* pragma(align(N)): N must be a positive power of two. */
            if (args.n != 1 || args.v[0]->kind != NK_INT) {
                bad_args(s, name, p);
                return 1;
            }
            align = args.v[0]->val;
            if (align == 0 || align > 4096 || (align & (align - 1)) != 0) {
                sema_diag(s, SEV_ERROR, 208, node_pos(p), 0,
                          "alignment must be a power of two in 1..4096");
                return 1;
            }
        } else if (args.n) {
            bad_args(s, name, p);
            return 1;
        }
        if (*prag & row->attr) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        *prag |= row->attr;
        /* Only align(N) writes the alignment.  This ran for every aggregate
           pragma with `align` left 0, so `pragma(align(16)) pragma(packed)`
           reset the alignment to 0 (align 1 reported) and silently discarded
           the written pragma.  spec/language.md §3.1 gives align(N) the
           meaning "alignment at least N" and packed "no padding between
           fields": the two are independent, and the spec never lets packed
           cancel an explicit alignment.  The pair also has to lower to the
           target's `packed, aligned(N)` attribute (lower/emit_type.c), which
           keeps N, so the layout model and the emitted C stay in step. */
        if (alignp && row->attr == PR_ALIGN)
            *alignp = align;
        return 0;
    }
    if (row->attr) {
        if (d->attrs.flags & row->attr) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        d->attrs.flags |= row->attr;
        if ((row->attr == PA_INLINE && (d->attrs.flags & PA_NOINLINE)) ||
            (row->attr == PA_NOINLINE && (d->attrs.flags & PA_INLINE))) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "'inline' and 'noinline' conflict");
            return 1;
        }
        return 0;
    }
    if (strcmp(intern_str(s->in, name, NULL), "section") == 0) {
        NodeList args = pragma_args(p);
        const char *sec = args.n == 1 ? arg_string(s, args.v[0]) : NULL;

        /* §3.1: "A pragma written twice for one target is an error" (E207).
           `section` has attr 0 in the table, so the duplicate check of the
           row->attr branch never saw it and the second one silently replaced
           the first.  A set section is this pragma's only marker. */
        if (d->attrs.section) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        if (!sec) {
            bad_args(s, name, p);
            return 1;
        }
        d->attrs.section = intern(s->in, sec, strlen(sec));
        return 0;
    }
    if (strcmp(intern_str(s->in, name, NULL), "target_features") == 0) {
        NodeList args = pragma_args(p);
        Sym *feat;

        /* Same E207 rule: `target_features` also has attr 0, so it needs its
           own marker, and the features array is the one it sets. */
        if (d->attrs.features) {
            sema_diag(s, SEV_ERROR, 207, node_pos(p), 0, "duplicate pragma '%s'",
                      intern_str(s->in, name, NULL));
            return 1;
        }
        if (!args.n) {
            bad_args(s, name, p);
            return 1;
        }
        feat = arena_alloc(s->arena, args.n * sizeof *feat);
        for (uint32_t i = 0; i < args.n; i++) {
            const char *f = arg_string(s, args.v[i]);

            if (!f) {
                bad_args(s, name, p);
                return 1;
            }
            /* Fill the new block at its own indices.  The loop used to index
               with d->attrs.nfeatures, which a previous pragma had already
               advanced, so a second pragma wrote past the end of the block it
               had just allocated: ASan reports a heap-buffer-overflow at the
               store below for a large argument list, and the arena's rounding
               hides it for a small one.  nfeatures is published once, after
               the loop, so a rejected argument list also leaves no
               half-filled array behind. */
            feat[i] = intern(s->in, f, strlen(f));
        }
        d->attrs.features = feat;
        d->attrs.nfeatures = args.n;
        return 0;
    }
    if (pragma_args(p).n) {
        bad_args(s, name, p);
        return 1;
    }
    return 0;
}
