/* cinclude_translate: the C header translator (cinclude.h, sema f11).

   One call runs the configured C preprocessor (cinc_pp.c, through the lowering stage's
   cc_run), parses the declarations (cdecl_*), maps them to foreign HirDefs
   (cmap_decls.c), translates the object-like macros by Q67 (cmacro.c), and
   returns what the resolver and the emitter need:

     defs the translated declarations and macro constants
     skipped_prelude the ones whose name is a prelude name (Q86): an
                       unqualified cinclude does not bring them into scope
     untranslated every name that could not be translated, with the
                       header it came from (Q67: naming a macro the translator
                       refused is an error naming the macro and its header)
     macro_hash SHA-256 of the predefined macro set under the cinclude
                       flags (Q158)
     cc_id the C compiler identity from the lowering stage's cc_probe, rendered by
                       target_cc_canon (Requirement 33, decision)

   The prelude-name skip list is the one hir_build_item.c's declare applies
   to a hand-written foreign declaration: a name reserved for a future
   primitive (prelude_reserved), a prelude primitive (prelude_prim), or a name
   the loaded prelude declares in its scope (C `free`). Such a name is not an
   error here: it is placed in skipped_prelude, and sema decides what an
   unqualified import makes visible.

   cinclude.c does not decide precedence against another declaration of the
   same name, report E209, or record the header in the unit; those belong to
   the resolver. cinclude_fill_rec is the one piece of the CincRec
   that needs the filesystem search order, and it is offered here for. */

#include "cinclude.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/strbuf.h"
#include "cinclude_int.h"
#include "driver/ccdrv.h"
#include "driver/target.h"
#include "fsutil.h"
#include "prelude.h"
#include "scope.h"
#include "sema.h"
#include "sema/cdecl.h"
#include "sema/tcfg.h"

/* ------------------------------------------------------- untranslated set */

void cinc_untr_add(Sema *s, CIncUntrSet *set, Sym name, const char *kind,
                   const char *hdr, const char *why, unsigned code) {
    CIncUntr *e;

    if (!s || !set || !name)
        return;
    if (set->n == set->cap) {
        uint32_t cap = set->cap ? set->cap * 2 : 16;

        set->v = xrealloc(set->v, cap * sizeof *set->v);
        set->cap = cap;
    }
    e = &set->v[set->n++];
    memset(e, 0, sizeof *e);
    e->name = name;
    e->kind = arena_strndup(s->arena, kind ? kind : "decl", kind ? strlen(kind) : 4);
    e->hdr = arena_strndup(s->arena, hdr ? hdr : "", hdr ? strlen(hdr) : 0);
    e->why = arena_strndup(s->arena, why ? why : "", why ? strlen(why) : 0);
    e->code = code;
}

void cinc_untr_free(CIncUntrSet *set) {
    if (!set)
        return;
    free(set->v);
    set->v = NULL;
    set->n = set->cap = 0;
}

static void publish_untr(Sema *s, const CIncUntrSet *set, CincResult *out) {
    if (!out)
        return;
    out->nuntr = set ? set->n : 0;
    if (!out->nuntr) {
        out->untranslated = NULL;
        out->untranslated_hdr = NULL;
        return;
    }
    out->untranslated = arena_alloc(s->arena, out->nuntr * sizeof *out->untranslated);
    out->untranslated_hdr = arena_alloc(s->arena, out->nuntr * sizeof *out->untranslated_hdr);
    for (uint32_t i = 0; i < out->nuntr; i++) {
        out->untranslated[i] = set->v[i].name;
        out->untranslated_hdr[i] = set->v[i].hdr;
    }
}

/* ------------------------------------------------------ prelude-name skip */

/* The names an unqualified import may not bring into scope: the check
   hir_build_item.c's declare makes for a hand-written foreign declaration
   (E209), plus the names the loaded prelude scope declares. Exported for
   the resolver, which applies the same partition to the rows of
   the compiler-provided C99 table. */
bool cinclude_prelude_name(Sema *s, Sym name) {
    ReservedClass r;
    HirDef *pre;

    if (!s || !name)
        return false;
    r = prelude_reserved(s, name);
    if (r == RS_ALWAYS)
        return true;
    pre = prelude_prim(s, name);
    if (pre && pre->kind != DK_CTOR && !(pre->flags & DF_COMPTIME_ONLY))
        return true;
    if (scope_member(prelude_scope(s), name))
        return true;
    return false;
}

/* ---------------------------------------------------------- the compiler */

static const char *cc_identity(Sema *s, const SemaOpts *o, const char *cc) {
    const CcInfo *ci = (const CcInfo *)(const void *)(o ? o->cc_info : NULL);
    CcInfo local;
    Sb b;
    const char *id;

    memset(&local, 0, sizeof local);
    if (!ci) {
        if (!cc_probe(cc && *cc ? cc : "cc", &local, s->diags))
            return arena_strndup(s->arena, "unknown", 7);
        ci = &local;
    }
    sb_init(&b);
    target_cc_canon(ci, &b);
    id = arena_strndup(s->arena, sb_str(&b), sb_len(&b));
    sb_free(&b);
    if (ci == &local) {
        free(local.path);
        free(local.name);
        free(local.version);
    }
    return id;
}

/* The preprocessor options common to every cinclude run: the configured C
   compiler, its target C flags and the -I/-D/-U the user gave (Q67, Q158). */
static void cinc_opts(const TargetCfg *cfg_in, TargetCfg *local_cfg, const SemaOpts *o,
                      const TargetCfg **cfg, CPPOpts *po) {
    if (cfg_in)
        *cfg = cfg_in;
    else {
        tcfg_host(local_cfg);
        *cfg = local_cfg;
    }
    memset(po, 0, sizeof *po);
    po->cc = (o && o->cc && *o->cc) ? o->cc : "cc";
    if (o) {
        po->incdirs = o->incdirs;
        po->nincdirs = o->nincdirs;
        po->defs = o->defs;
        po->ndefs = o->ndefs;
        po->undefs = o->undefs;
        po->nundefs = o->nundefs;
        if (o->ncflags) {
            po->cflags = o->cflags;
            po->ncflags = o->ncflags;
        } else if (o->tcfg) {
            po->cflags = (const char **)o->tcfg->cflags;
            po->ncflags = o->tcfg->ncflags;
        }
    }
}

int cinclude_translate_full(Sema *s, const char *real, const char *name, bool quoted,
                            const SemaOpts *o, CincResult *out, CIncUntrSet *untr,
                            Pos at) {
    TargetCfg local_cfg;
    const TargetCfg *cfg;
    CPPOpts po;
    CPPResult r;
    char err[512];
    CPPStatus pst;
    const char *hdr;
    Arena *ar = NULL;
    CUnit *u;
    CParse p;
    CICEEnv env;
    HirDefs all;
    CIncUntrSet local_untr;
    CIncUntrSet *us = untr;
    const char *header = name ? name : "<cinclude>";

    if (!s || !out)
        return 1;
    memset(out, 0, sizeof *out);
    if (!us) {
        memset(&local_untr, 0, sizeof local_untr);
        us = &local_untr;
    }
    /* The prelude-name skip list needs the prelude scope. prelude_load is
       idempotent (a second call finds the loaded modules and re-declares
       nothing new), so call it unconditionally: the driver has already done
       so, but a tool or a unit test may have touched a prelude primitive
       without loading the units, leaving the scope created but empty. */
    (void)prelude_load(s);

    cinc_opts(o ? o->tcfg : NULL, &local_cfg, o, &cfg, &po);
    /* A quoted include is named by its canonical path, so the temporary file
       cinc_decls writes resolves against the header's own directory and not
       against $TMPDIR. */
    hdr = quoted ? (real && *real ? real : name) : name;
    if (!hdr) {
        if (us == &local_untr)
            cinc_untr_free(&local_untr);
        return 1;
    }

    memset(&r, 0, sizeof r);
    err[0] = 0;
    pst = cinc_decls(&po, hdr, quoted, NULL, &r, err, sizeof err);
    if (pst != CPP_OK) {
        sema_diag(s, SEV_ERROR, 402, at, 0,
                  "cannot preprocess C header '%s': %s", header,
                  err[0] ? err : "the C preprocessor failed");
        cpp_result_free(&r);
        if (us == &local_untr)
            cinc_untr_free(&local_untr);
        return 1;
    }

    out->cc_id = cc_identity(s, o, po.cc);
    memcpy(out->macro_hash, r.macro_hash, sizeof out->macro_hash);

    ar = arena_new();
    {
        uint32_t ntok = 0;
        const CTok *toks = clex_run(ar, r.text ? r.text : "", r.len, header, &ntok);

        u = cunit_new(ar);
        memset(&p, 0, sizeof p);
        cparse_init(&p, ar, s->in, toks, ntok, u);
        memset(&env, 0, sizeof env);
        cdecl_ice_env(&env, &p, cfg, ar);
        p.ice = &env;
        cparse_run(&p);
    }
    for (uint32_t i = 0; i < u->ntags; i++)
        if (u->tags[i] && u->tags[i]->kind == CTY_ENUM && u->tags[i]->complete)
            (void)ctype_enum_underlying(&p, cfg, u->tags[i]);

    memset(&all, 0, sizeof all);
    (void)cmap_decls(s, cfg, u, header, &all, us, at);

    {
        CMacroSet set;

        memset(&set, 0, sizeof set);
        cinc_macros(r.dump, r.base_dump, s->in, &set);
        if (cinc_probe(&po, hdr, quoted, NULL, &set, err, sizeof err) != CPP_OK) {
            /* the macros stay reported, with expanded == NULL: cmacro marks
               them untranslated rather than guessing a value */
            err[0] = 0;
        }
        (void)cmacro_translate(s, cfg, &set, ar, &env, header, &all, us, at);
        cinc_macros_free(&set);
    }

    /* the prelude-name partition (two-pass exact allocation to avoid O(N^2)) */
    {
        uint32_t n_skip = 0, n_keep = 0;

        for (uint32_t i = 0; i < all.n; i++) {
            HirDef *d = all.v[i];

            if (!d)
                continue;
            if (cinclude_prelude_name(s, d->name))
                n_skip++;
            else
                n_keep++;
        }
        if (n_skip)
            out->skipped_prelude.v = arena_alloc(s->arena, n_skip * sizeof *out->skipped_prelude.v);
        if (n_keep)
            out->defs.v = arena_alloc(s->arena, n_keep * sizeof *out->defs.v);
        for (uint32_t i = 0; i < all.n; i++) {
            HirDef *d = all.v[i];

            if (!d)
                continue;
            if (cinclude_prelude_name(s, d->name))
                out->skipped_prelude.v[out->skipped_prelude.n++] = d;
            else
                out->defs.v[out->defs.n++] = d;
        }
    }

    publish_untr(s, us, out);
    arena_free(ar);
    cpp_result_free(&r);
    if (us == &local_untr)
        cinc_untr_free(&local_untr);
    return 0;
}

int cinclude_translate(Sema *s, const char *real, const char *name, bool quoted,
                       const SemaOpts *o, CincResult *out, Pos at) {
    CIncUntrSet untr;

    memset(&untr, 0, sizeof untr);
    {
        int rc = cinclude_translate_full(s, real, name, quoted, o, out, &untr, at);

        cinc_untr_free(&untr);
        return rc;
    }
}

/* The macro-set hash of a header the C99 table answers (sema, Q158): no
   translation runs, but the interface still records the predefined-macro
   state the include depends on. A preprocessor that cannot run leaves the
   hash empty and raises no diagnostic — the table path does not need a C
   compiler. */
int cinclude_macro_hash(Sema *s, const SemaOpts *o, char out[65], const char **cc_id) {
    TargetCfg local_cfg;
    const TargetCfg *cfg;
    CPPOpts po;
    char err[256];

    if (out)
        out[0] = 0;
    if (cc_id)
        *cc_id = NULL;
    if (!s)
        return 1;
    cinc_opts(o ? o->tcfg : NULL, &local_cfg, o, &cfg, &po);
    (void)cfg;
    err[0] = 0;
    if (cinc_macro_hash(&po, out, err, sizeof err) != CPP_OK) {
        if (out)
            out[0] = 0;
        return 1;
    }
    if (cc_id)
        *cc_id = cc_identity(s, o, po.cc);
    return 0;
}

bool cinclude_xlate_untranslated(const CincXlate *x, Sym name, const char **hdr, bool *macro) {
    if (!x || !name)
        return false;
    for (uint32_t k = 0; k < x->nuntr; k++)
        if (x->untr[k].name == name) {
            if (hdr)
                *hdr = x->untr[k].hdr;
            if (macro)
                *macro = x->untr[k].macro;
            return true;
        }
    return false;
}

bool cinclude_untranslated(const HirUnit *u, Sym name, const char **hdr, bool *macro) {
    if (!u || !name)
        return false;
    for (uint32_t i = 0; i < u->ncinx; i++)
        if (cinclude_xlate_untranslated(&u->cinx[i], name, hdr, macro))
            return true;
    return false;
}

/* --------------------------------------------------------- the CincRec */
/* The last component of a path: a record's `rel` is a path relative to a
   search root and never an absolute path (Requirement 10), so a header name
   written as an absolute path is recorded by its file name. */
static const char *cinc_base(const char *p) {
    const char *s = p ? strrchr(p, '/') : NULL;

    return s ? s + 1 : (p ? p : "");
}

void cinclude_fill_rec(Sema *s, const SemaOpts *o, const char *unit_dir,
                       const char *real, const char *name, bool quoted,
                       const CincResult *res, CincRec *rec) {
    const char *nm = name ? name : "";

    if (!s || !rec)
        return;
    memset(rec, 0, sizeof *rec);
    rec->name = arena_strndup(s->arena, nm, strlen(nm));
    rec->quoted = quoted;
    rec->rel = rec->name[0] == '/' ? arena_strndup(s->arena, cinc_base(nm), strlen(cinc_base(nm)))
                                   : rec->name;
    rec->root_kind = -1;
    if (quoted && unit_dir && real) {
        char *ud = fs_realpath(unit_dir);
        char *hd = fs_dirname(real);

        if (ud && hd && strcmp(ud, hd) == 0) {
            rec->root_kind = 0;
            rec->rel = arena_strndup(s->arena, nm, strlen(nm));
        }
        free(ud);
        free(hd);
    }
    if (rec->root_kind < 0 && o && real) {
        for (uint32_t i = 0; i < o->nincdirs; i++) {
            char *p, *rp;

            if (!o->incdirs[i])
                continue;
            p = fs_join(o->incdirs[i], nm);
            rp = fs_realpath(p);
            free(p);
            if (rp && strcmp(rp, real) == 0) {
                rec->root_kind = 1;
                free(rp);
                break;
            }
            free(rp);
        }
        if (rec->root_kind < 0 && o->std_dir) {
            char *p = fs_join(o->std_dir, nm);
            char *rp = fs_realpath(p);

            free(p);
            if (rp && strcmp(rp, real) == 0)
                rec->root_kind = 2;
            free(rp);
        }
    }
    if (real && fs_is_regular(real)) {
        size_t n = 0;
        char *buf = fs_read_all(real, &n);

        if (buf) {
            fs_sha256_hex(buf, n, rec->sha);
            free(buf);
        }
    }
    if (res && res->macro_hash[0])
        memcpy(rec->macros, res->macro_hash, sizeof rec->macros);
    /* the C compiler identity the translation ran under (Requirement 33);
       the configuration hash's `cc` key carries it too when --cc probed */
    if (res && res->cc_id)
        rec->cc = res->cc_id;
}
