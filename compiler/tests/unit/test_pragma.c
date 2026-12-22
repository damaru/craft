#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "syntax/ast_priv.h"
#include "base/diag_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HirUnit *build(Sema *s, const char *src) {
    FileId f = srcmap_add(s->map, "p.craft", src, strlen(src));
    ParseOpts po;
    Node *file;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    file = (Node *)parse_file(s->ast, f, &po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = file;
    u->scope = scope_new(s, NULL, 1);
    if (file)
        hir_items(s, u, file->list.v, file->list.n);
    return u;
}

int main(void) {
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "pragma(dynamic);\npragma(fp(contract));\n"
                              "pragma(inline) fn f() { }\n"
                              "pragma(section(\".x\")) const N: i32 = 1;\n");

        CHECK(diags_count(s->diags, SEV_ERROR) == 0);
        CHECK(u->dynamic);
        CHECK_EQ_INT(u->fp_mode, FPM_CONTRACT);
        {
            HirDef *f = scope_lookup(u->scope, intern(s->in, "f", 1), 0, UINT32_MAX);
            HirDef *n = scope_lookup(u->scope, intern(s->in, "N", 1), 0, UINT32_MAX);

            CHECK(f && (f->attrs.flags & PA_INLINE));
            CHECK(n && n->attrs.section != 0);
            CHECK_EQ_STR(intern_str(s->in, n->attrs.section, NULL), ".x");
        }
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(no_such);\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);
        CHECK_EQ_INT((int)s->diags->v[0].code, 208);                /* E208 unknown */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(vectorize);\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E205 reserved */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(inline) const N: i32 = 1;\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E206 placement */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(inline) pragma(inline) fn f() { }\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E207 duplicate */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "pragma(align(16)) pragma(packed)\n"
                              "struct S { a: u8, b: u32 }\n");

        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        {
            HirDef *d = scope_lookup(u->scope, intern(s->in, "S", 1), 0, UINT32_MAX);

            CHECK(d && d->kind == DK_STRUCT);
            CHECK(d && (d->as.agg.pragmas & (PR_ALIGN | PR_PACKED)) ==
                           (PR_ALIGN | PR_PACKED));
            /* spec/language.md §3.1: align(N) is "alignment at least N" and
               packed is "no padding between fields"; the second pragma must
               not clear the alignment the first one asked for, which is what
               `--dump-layout-checks` reported as align = 1 before. */
            CHECK(d && d->as.agg.align == 16);
            CHECK(d && d->as.agg.fields.n == 2);
        }
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(fp(slow));\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E208 bad argument */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        /* §3.1: "A pragma written twice for one target is an error"; the unit
           is the target of its file pragmas, so E207. */
        build(s, "pragma(dynamic);\npragma(dynamic);\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E207 duplicate */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(fp(contract));\npragma(fp(strict));\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E207 duplicate */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "pragma(dynamic);\npragma(fp(contract));\n");

        /* Two different file pragmas in a row are legal (Q203, the rule
           err_pragma_semi_second records). */
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        CHECK(u->dynamic);
        CHECK_EQ_INT(u->fp_mode, FPM_CONTRACT);
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "pragma(target_features(\"sse2\", \"avx\")) fn f() { }\n");

        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        {
            HirDef *f = scope_lookup(u->scope, intern(s->in, "f", 1), 0, UINT32_MAX);

            CHECK(f && f->attrs.nfeatures == 2);
            CHECK(f && f->attrs.features != NULL);
            CHECK(f && strcmp(intern_str(s->in, f->attrs.features[0], NULL), "sse2") == 0);
            CHECK(f && strcmp(intern_str(s->in, f->attrs.features[1], NULL), "avx") == 0);
        }
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        /* §3.1: a pragma written twice for one target is E207.  The second
           one used to continue at the old nfeatures while holding a freshly
           allocated array, writing past its end. */
        build(s, "pragma(target_features(\"a\", \"b\"))\n"
                 "pragma(target_features(\"c\", \"d\"))\n"
                 "fn f() { }\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E207 duplicate */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        build(s, "pragma(section(\".a\")) pragma(section(\".b\")) const N: i32 = 1;\n");
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);     /* E207 duplicate */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "pragma(inline) fn f() { }\n");
        const Node *pr = (u->ast && u->ast->list.n) ? u->ast->list.v[0]->pragmas.v[0] : NULL;
        HirDef *f = scope_lookup(u->scope, intern(s->in, "f", 1), 0, UINT32_MAX);

        /* SM-H7a / SM-H7c: a missing pragma node or a missing def is refused,
           not dereferenced. */
        CHECK(pr != NULL);
        CHECK_EQ_INT(pragma_item(s, NULL, pr), 0);
        CHECK_EQ_INT(pragma_item(s, f, NULL), 0);
        sema_free(s);
    }

    TEST_MAIN_END()
}
