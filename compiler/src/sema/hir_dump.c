#include "hir.h"

#include <stdio.h>
#include <string.h>

#include "ct/hyg.h"
#include "ct/value.h"

#include "sema.h"

static const char *def_kind_name(DefKind k) {
    switch (k) {
    case DK_PRIM: return "prim";
    case DK_CTOR: return "ctor";
    case DK_STRUCT: return "struct";
    case DK_ENUM: return "enum";
    case DK_UNION: return "union";
    case DK_ALIAS: return "alias";
    case DK_VARIANT: return "variant";
    case DK_FIELD: return "field";
    case DK_FN: return "fn";
    case DK_CTFN: return "comptime fn";
    case DK_METHOD: return "method";
    case DK_FOREIGN_FN: return "foreign-fn";
    case DK_FOREIGN_TYPE: return "foreign-type";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    case DK_REQ: return "requirement";
    case DK_REQ_OP: return "req-op";
    case DK_SATISFY: return "satisfy";
    case DK_LAW: return "law";
    case DK_TEST: return "test";
    case DK_MODULE: return "module";
    case DK_LOCAL: return "local";
    case DK_PARAM: return "param";
    case DK_TPARAM: return "tparam";
    case DK_CPARAM: return "cparam";
    case DK_LPARAM: return "lparam";
    case DK_LABEL: return "label";
    default: return "none";
    }
}

static void dump_def(Sema *s, const HirDef *d, FILE *out, int depth) {
    char buf[256];

    for (int i = 0; i < depth; i++)
        fputc(' ', out);
    fprintf(out, "%s %s", def_kind_name(d->kind), intern_str(s->in, d->name, NULL));
    if (d->hyg)
        fprintf(out, " #h%u", d->hyg);
    if (d->flags & DF_PUB)
        fputs(" +pub", out);
    if (d->kind == DK_CONST || d->kind == DK_VAR || d->kind == DK_FIELD || d->kind == DK_PARAM) {
        HirTy *ty = d->kind == DK_FIELD ? d->as.field.ty : d->kind == DK_PARAM ? d->as.local.ty : d->as.cnst.ty;

        if (ty)
            fprintf(out, ": %s", hty_str(s, ty, buf, sizeof buf));
        if (d->kind == DK_CONST && d->as.cnst.cval) {
            Sb sb;

            sb_init(&sb);
            ctv_print(&sb, d->as.cnst.cval);
            fprintf(out, " = %s", sb_str(&sb));
            sb_free(&sb);
        }
    }
    if (d->kind == DK_LAW)
        fprintf(out, " %s", d->as.law.mode ? intern_str(s->in, d->as.law.mode, NULL) : "open");
    if (d->kind == DK_FN || d->kind == DK_CTFN || d->kind == DK_METHOD || d->kind == DK_FOREIGN_FN) {
        fputc('(', out);
        for (uint32_t i = 0; i < d->as.fn.params.n; i++) {
            const HirDef *p = d->as.fn.params.v[i];

            if (i)
                fputs(", ", out);
            fputs(intern_str(s->in, p->name, NULL), out);
            if (p->as.local.ty)
                fprintf(out, ": %s", hty_str(s, p->as.local.ty, buf, sizeof buf));
        }
        fputc(')', out);
        if (d->as.fn.ret)
            fprintf(out, " -> %s", hty_str(s, d->as.fn.ret, buf, sizeof buf));
        else
            fputs(" -> diverges", out);
    }
    fputc('\n', out);
    if (d->kind == DK_STRUCT || d->kind == DK_UNION)
        for (uint32_t i = 0; i < d->as.agg.fields.n; i++)
            dump_def(s, d->as.agg.fields.v[i], out, depth + 2);
    if (d->kind == DK_ENUM)
        for (uint32_t i = 0; i < d->as.en.variants.n; i++)
            dump_def(s, d->as.en.variants.v[i], out, depth + 2);
}

void hir_dump_unit(Sema *s, const HirUnit *u, FILE *out) {
    if (!u)
        return;
    for (uint32_t i = 0; i < u->items.n; i++)
        if (u->items.v[i])
            dump_def(s, u->items.v[i], out, 0);
}
