#include "cmd_sema.h"

#include <stdio.h>
#include <string.h>

#include "base/diag.h"
#include "base/intern.h"
#include "base/json.h"
#include "cmds.h"
#include "driver/paths.h"
#include "driver/target.h"
#include "sema/hir.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"

/* `craft api FILE.craft` (spec/proposals/craft-api-cli.md):
 * Inspect public unit signatures, types, functions, methods, requirements,
 * and laws in human-readable or `--json` format. */

static const char *item_kind_str(uint32_t k) {
    switch (k) {
    case DK_FN:      return "fn";
    case DK_CTFN:    return "comptime fn";
    case DK_METHOD:  return "method";
    case DK_STRUCT:  return "struct";
    case DK_ENUM:    return "enum";
    case DK_UNION:   return "union";
    case DK_ALIAS:   return "type";
    case DK_CONST:   return "const";
    case DK_VAR:     return "var";
    case DK_REQ:     return "protocol";
    case DK_LAW:     return "law";
    default:         return NULL;
    }
}

int cmd_api(Session *s) {
    const Options *o = s->opt;
    Paths paths;
    TargetCfg tcfg;
    SemaOpts so;
    Sema *sema;
    HirUnit *u;
    uint32_t i;
    bool first = true;

    if (o->nfiles == 0) {
        fprintf(stderr, "craft: error: api requires at least one input file\n");
        return 2;
    }
    (void)paths_find(o->argv0, &paths);
    if (cmd_target_cfg(o, &tcfg) != 0) {
        paths_free(&paths);
        return 2;
    }

    so = (SemaOpts){ 0 };
    so.json = o->json;
    so.incdirs = o->incdirs;
    so.nincdirs = (uint32_t)o->nincdirs;
    so.cc = o->cc;
    so.cflags = o->cc_flags;
    so.ncflags = (uint32_t)o->ncc_flags;
    so.defs = o->defs;
    so.ndefs = (uint32_t)o->ndefs;
    so.undefs = o->undefs;
    so.nundefs = (uint32_t)o->nundefs;
    so.std_dir = (o->std_dir && o->std_dir[0]) ? o->std_dir : paths.std_dir;
    so.out_dir = o->sci_dir;
    so.cache_root = o->cache_dir;
    so.no_cache = o->no_cache;
    so.build_dir = o->build_dir;
    so.tcfg = &tcfg;

    sema = sema_new(&so);
    (void)prelude_load(sema);
    u = sema_load_main(sema, o->files[0]);
    if (!u) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        fprintf(stderr, "craft: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return 2;
    }
    (void)unit_process(sema, u);
    if (diags_count(sema->diags, SEV_ERROR) > 0) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return 1;
    }

    if (o->json) {
        fputs("{\"unit\":", stdout);
        json_str(stdout, o->files[0]);
        fputs(",\"items\":[", stdout);
    } else {
        printf("unit %s\n", o->files[0]);
    }

    for (i = 0; i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];
        const char *ks;
        const char *nm;

        if (!d || !(d->flags & DF_PUB))
            continue;
        ks = item_kind_str(d->kind);
        if (!ks)
            continue;
        nm = d->name ? intern_str(sema->in, d->name, NULL) : "";
        if (o->json) {
            if (!first)
                fputc(',', stdout);
            first = false;
            fputs("{\"kind\":", stdout);
            json_str(stdout, ks);
            fputs(",\"name\":", stdout);
            json_str(stdout, nm ? nm : "");
            if (d->kind == DK_METHOD && d->as.fn.self_ty && d->as.fn.self_ty->name) {
                const char *rn = intern_str(sema->in, d->as.fn.self_ty->name, NULL);
                fputs(",\"receiver\":", stdout);
                json_str(stdout, rn ? rn : "");
            }
            fputc('}', stdout);
        } else {
            if (d->kind == DK_METHOD && d->as.fn.self_ty && d->as.fn.self_ty->name) {
                const char *rn = intern_str(sema->in, d->as.fn.self_ty->name, NULL);
                printf("  pub %s %s.%s\n", ks, rn ? rn : "", nm ? nm : "");
            } else {
                printf("  pub %s %s\n", ks, nm ? nm : "");
            }
        }
    }

    if (o->json)
        fputs("]}\n", stdout);

    sema_free(sema);
    paths_free(&paths);
    target_free(&tcfg);
    return 0;
}
