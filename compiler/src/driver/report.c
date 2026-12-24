#include "report.h"

#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/diag.h"
#include "base/hash.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "ct/embed.h"
#include "sema/cinclude.h"
#include "sema/fsutil.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "syntax/ast.h"

static const char *family_name(CcFamily f) {
    switch (f) {
    case CC_GCC: return "gcc";
    case CC_CLANG: return "clang";
    case CC_MSVC: return "msvc";
    default: return "unknown";
    }
}

static const char *fp_mode_name(int mode) {
    switch (mode) {
    case FPM_CONTRACT: return "contract";
    case FPM_REASSOC: return "reassoc";
    default: return "strict";
    }
}

static const char *binding_label(const TargetCfg *c, int idx) {
    static const char *const defaults[4] = { "posix", "posix", "posix", "system" };
    const char *b;

    if (!c)
        return "none";
    b = c->binding_path[idx];
    if (b && *b)
        return b;
    switch (idx) {
    case 0: return c->gc_binding == BIND_NONE ? "none" : defaults[0];
    case 1: return c->thread_binding == BIND_NONE ? "none" : defaults[1];
    case 2: return c->os_binding == BIND_NONE ? "none" : defaults[2];
    default: return c->math_binding == BIND_NONE ? "none" : defaults[3];
    }
}

static const char *sym_text(const ReportCtx *ctx, Sym sym) {
    const char *s;

    if (!sym)
        return "";
    s = (ctx->sema && ctx->sema->in) ? intern_str(ctx->sema->in, sym, NULL)
                                     : intern_str_any(sym);
    return s ? s : "";
}

static const char *unit_label(const ReportCtx *ctx, size_t i) {
    const HirUnit *u;

    if (!ctx || !ctx->units || i >= ctx->nunits)
        return "?";
    if (ctx->unit_names && ctx->unit_names[i] && *ctx->unit_names[i])
        return ctx->unit_names[i];
    u = ctx->units[i];
    if (u && u->mod && u->mod->rel && *u->mod->rel)
        return u->mod->rel;
    if (u && ctx->sema && ctx->sema->map)
        return srcmap_path(ctx->sema->map, u->file);
    return "?";
}

static void print_prelude(FILE *out, const Paths *paths, const char *name) {
    char *path = NULL;
    char *text = NULL;
    size_t n = 0;

    if (paths && paths->prelude_dir) {
        path = fs_join(paths->prelude_dir, name);
        if (path)
            text = fs_read_all(path, &n);
    }
    if (text) {
        char hex[65];

        fs_sha256_hex(text, n, hex);
        fprintf(out, "prelude %s sha256=%s path=prelude/%s\n", name, hex, name);
        free(text);
    } else {
        fprintf(out, "prelude %s sha256=missing path=prelude/%s\n", name, name);
    }
    free(path);
}

static void print_config(FILE *out, const TargetCfg *cfg) {
    char buf[8192];
    size_t off = 0;

    fprintf(out, "target %s\n", cfg && cfg->name && *cfg->name ? cfg->name : "host");
    if (!cfg)
        return;
    memset(buf, 0, sizeof buf);
    tcfg_text(cfg, buf, sizeof buf);
    while (buf[off]) {
        size_t end = off;

        while (buf[end] && buf[end] != '\n')
            end++;
        if (end > off)
            fprintf(out, "config %.*s\n", (int)(end - off), buf + off);
        if (!buf[end])
            break;
        off = end + 1;
    }
}

static void print_flags(FILE *out, const ReportCtx *ctx) {
    const Options *o = ctx->opt;
    char **flags = NULL;
    size_t n = 0, i;
    const char *const *fp = NULL;
    size_t nfp = 0;

    fprintf(out, "ccflag %s\n", "-std=c99");
    fprintf(out, "ccflag %s\n", "-Wno-unknown-pragmas");
    if (o && o->strict_c) {
        fprintf(out, "ccflag %s\n", "-Wall");
        fprintf(out, "ccflag %s\n", "-Wextra");
        fprintf(out, "ccflag %s\n", "-pedantic");
        fprintf(out, "ccflag %s\n", "-Werror");
    }
    if (cc_options(ctx->cfg, o, &flags, &n, NULL)) {
        for (i = 0; i < n; i++)
            if (flags[i])
                fprintf(out, "ccflag %s\n", flags[i]);
    }
    for (i = 0; i < n; i++)
        free(flags[i]);
    free(flags);
    if (ctx->cc) {
        fp = cc_fp_flags(ctx->cc, &nfp);
        for (i = 0; i < nfp; i++)
            if (fp && fp[i])
                fprintf(out, "ccflag %s\n", fp[i]);
    }
}

static void print_attrs(FILE *out, const ReportCtx *ctx, const char *unit,
                        const HirDef *d) {
    static const struct { uint32_t bit; const char *name; } table[] = {
        { PA_INLINE, "inline" },
        { PA_NOINLINE, "noinline" },
        { PA_COLD, "cold" },
        { PA_HOT, "hot" },
        { PA_NAKED, "naked" },
        { PA_INTERRUPT, "interrupt" },
        { PA_NO_RESTRICT, "no_restrict" },
        { PA_WEAK, "weak" },
        { PA_USED, "used" }
    };
    const char *sym = d->name ? sym_text(ctx, d->name) : "?";
    size_t i;
    uint32_t k;

    for (i = 0; i < sizeof table / sizeof table[0]; i++) {
        if (!(d->attrs.flags & table[i].bit))
            continue;
        fprintf(out, "extension unit=%s kind=attribute name=%s symbol=%s\n",
                unit, table[i].name, sym);
        if ((table[i].bit == PA_COLD || table[i].bit == PA_HOT) &&
            (!ctx->cc || ctx->cc->fam == CC_UNKNOWN || ctx->cc->fam == CC_MSVC))
            fprintf(out, "note attribute %s on %s is a hint dropped for compiler family %s\n",
                    table[i].name, sym,
                    ctx->cc ? family_name(ctx->cc->fam) : "unknown");
    }
    if (d->attrs.section)
        fprintf(out, "extension unit=%s kind=attribute name=section symbol=%s value=%s\n",
                unit, sym, sym_text(ctx, d->attrs.section));
    for (k = 0; k < d->attrs.nfeatures; k++)
        fprintf(out, "extension unit=%s kind=target_features symbol=%s value=%s\n",
                unit, sym, sym_text(ctx, d->attrs.features[k]));
}

typedef struct AsmScan {
    FILE *out;
    const char *unit;
    unsigned count;
} AsmScan;

static int visit_asm(const Node *n, int depth, void *ud) {
    AsmScan *a = ud;

    (void)depth;
    if (n && n->kind == NK_ASM) {
        a->count++;
        fprintf(a->out, "extension unit=%s kind=asm use=%u\n", a->unit, a->count);
    }
    return 0;
}

static void print_unit_extensions(FILE *out, const ReportCtx *ctx, size_t i,
                                  const HirUnit *u, const char *label) {
    uint32_t k;

    if (!u)
        return;
    for (k = 0; k < u->items.n; k++) {
        const HirDef *d = u->items.v[k];
        const char *sym;
        uint32_t prag = 0;
        uint64_t align = 0;

        if (!d)
            continue;
        if (d->kind == DK_STRUCT || d->kind == DK_UNION) {
            prag = d->as.agg.pragmas;
            align = d->as.agg.align;
        } else if (d->kind == DK_ENUM) {
            prag = d->as.en.pragmas;
        }
        sym = d->name ? sym_text(ctx, d->name) : "?";
        if (prag & PR_PACKED)
            fprintf(out, "extension unit=%s kind=packed symbol=%s\n", label, sym);
        if (prag & PR_ALIGN)
            fprintf(out, "extension unit=%s kind=align align=%llu symbol=%s\n",
                    label, (unsigned long long)align, sym);
        print_attrs(out, ctx, label, d);
    }
    if (u->ast) {
        AsmScan a;

        a.out = out;
        a.unit = label;
        a.count = 0;
        ast_visit(u->ast, visit_asm, NULL, &a);
    }
    (void)i;
}

static void print_units(FILE *out, const ReportCtx *ctx) {
    size_t i;

    if (!ctx->units)
        return;
    for (i = 0; i < ctx->nunits; i++) {
        const HirUnit *u = ctx->units[i];
        const char *label = unit_label(ctx, i);
        uint32_t k;

        if (!u)
            continue;
        for (k = 0; k < u->nembeds; k++) {
            const EmbedRec *e = &u->embeds[k];

            fprintf(out, "embed %s root=%d len=%llu sha256=%s\n",
                    e->rel ? e->rel : "", e->root_kind,
                    (unsigned long long)e->len, e->sha);
        }
        for (k = 0; k < u->ncincs; k++) {
            const CincRec *r = &u->cincs[k];
            const char *root = "include";

            if (r->root_kind == 0)
                root = "file";
            else if (r->root_kind == 2)
                root = "std";
            else if (r->root_kind == -1)
                root = "cc";
            fprintf(out, "header %s %s root=%s rel=%s sha256=%s macros=%s\n",
                    r->name ? r->name : "?", r->quoted ? "quoted" : "bare",
                    root, r->rel ? r->rel : "", r->sha, r->macros);
        }
        print_unit_extensions(out, ctx, i, u, label);
        if (u->fp_mode != FPM_STRICT) {
            const char *const *flags = NULL;
            size_t nf = 0, j;
            bool have = false;

            if (ctx->cc)
                have = cc_fp_relaxed(ctx->cc, u->fp_mode, &flags, &nf, NULL);
            fprintf(out, "relaxed unit=%s mode=%s flags=", label,
                    fp_mode_name(u->fp_mode));
            if (have) {
                for (j = 0; j < nf; j++) {
                    if (j)
                        fputc(' ', out);
                    fputs(flags && flags[j] ? flags[j] : "", out);
                }
            }
            fputc('\n', out);
        }
    }
}

int report_write(const ReportCtx *ctx, FILE *out) {
    bool restrict_on;
    const char *simd;

    if (!ctx || !out)
        return 2;
    fprintf(out, "build report\n");
    print_config(out, ctx->cfg);
    if (ctx->cc) {
        fprintf(out, "compiler path=%s name=%s version=%s family=%s macro_hash=%s flt_eval_method=%d\n",
                ctx->cc->path ? ctx->cc->path : "",
                ctx->cc->name ? ctx->cc->name : "unknown",
                ctx->cc->version ? ctx->cc->version : "unknown",
                family_name(ctx->cc->fam),
                ctx->cc->macro_hash,
                ctx->cc->flt_eval_method);
    } else {
        fprintf(out, "compiler name=unknown version=unknown family=unknown\n");
    }
    print_flags(out, ctx);
    fprintf(out, "binding gc=%s thread=%s os=%s math=%s\n",
            binding_label(ctx->cfg, 0), binding_label(ctx->cfg, 1),
            binding_label(ctx->cfg, 2), binding_label(ctx->cfg, 3));
    if (ctx->set) {
        fprintf(out, "linked gc=%s thread=%s os=%s math=%s thread_name=%s os_name=%s\n",
                ctx->set->gc ? "yes" : "no",
                ctx->set->thread ? "yes" : "no",
                ctx->set->os ? "yes" : "no",
                ctx->set->math ? "yes" : "no",
                ctx->set->thread_name ? ctx->set->thread_name : "",
                ctx->set->os_name ? ctx->set->os_name : "");
        if (ctx->set->fell_back)
            fprintf(out, "note thread binding fell back to %s\n",
                    ctx->set->thread_name ? ctx->set->thread_name : "single");
    } else {
        fprintf(out, "linked gc=no thread=no os=no math=no\n");
    }
    print_prelude(out, ctx->paths, "c99.craft");
    print_prelude(out, ctx->paths, "laws.craft");
    restrict_on = !(ctx->opt && ctx->opt->restrict_mode &&
                    strcmp(ctx->opt->restrict_mode, "off") == 0);
    fprintf(out, "config restrict=%s\n", restrict_on ? "on" : "off");
    fprintf(out, "restrict %s\n", restrict_on ? "on" : "off");
    simd = (ctx->opt && ctx->opt->simd_mode) ? ctx->opt->simd_mode :
           (ctx->cfg && ctx->cfg->simd == SIMD_VECTOR_SIZE ? "vector_size" : "portable");
    fprintf(out, "simd %s\n", simd);
    if (strcmp(simd, "vector_size") == 0)
        fprintf(out, "extension kind=vector_size\n");
    if (ctx->cfg) {
        uint32_t i;

        fprintf(out, "features");
        for (i = 0; i < ctx->cfg->nfeatures; i++)
            fprintf(out, " %s", ctx->cfg->features[i] ? ctx->cfg->features[i] : "");
        fprintf(out, "\n");
    }
    print_units(out, ctx);
    if (!ctx->cc || ctx->cc->fam == CC_UNKNOWN)
        fprintf(out, "warning floating-point contraction not controlled: "
                     "results may differ from the IEEE semantics of \xC2\xA7" "4.1\n");
    return 0;
}

int report_emit(const ReportCtx *ctx) {
    const Options *o;

    if (!ctx)
        return 2;
    o = ctx->opt;
    if (!o || (!o->report && !o->report_file))
        return 0;
    if (o->json && o->report && !o->report_file) {
        fprintf(stderr, "craft: error: --report writes plain text to stdout and "
                        "cannot be used with --json\n");
        return 2;
    }
    if (o->report_file) {
        FILE *f = fopen(o->report_file, "w");

        if (!f) {
            fprintf(stderr, "craft: error: cannot write %s\n", o->report_file);
            return 2;
        }
        report_write(ctx, f);
        if (fclose(f) != 0) {
            fprintf(stderr, "craft: error: cannot write %s\n", o->report_file);
            return 2;
        }
        return 0;
    }
    return report_write(ctx, stdout);
}
