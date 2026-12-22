#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "tyfix.h"
#include "base/codes.h"
#include "driver/ccdrv.h"
#include "lower/emit_int.h"
#include "sema/hir.h"
#include "sema/tcfg.h"

/* M6c1 c35: the attribute table per compiler family, E410 for an attribute
   the family cannot lower, and cold/hot dropped as hints with a note. */

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static void setup(TyFix *f, Cw **wp, Emit *e, CcInfo *cc) {
    tyfix_new(f);
    *wp = cw_new(f->arena, f->map, "t.craft", false);
    memset(e, 0, sizeof *e);
    memset(cc, 0, sizeof *cc);
    e->a = f->arena;
    e->cw = *wp;
    e->d = f->diags;
    e->tctx = f->tc;
    e->cc = cc;
}

static void test_gnu_attrs(TyFix *f) {
    Cw *w;
    Emit e;
    CcInfo cc;
    HirDef fn;
    Sym feats[2];
    const char *s;
    char *out;

    setup(f, &w, &e, &cc);
    cc.fam = CC_GCC;
    cc.name = "gcc";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "f", 1);
    fn.attrs.flags = PA_INLINE | PA_NOINLINE | PA_COLD | PA_WEAK | PA_USED |
                     PA_NAKED | PA_INTERRUPT;
    fn.attrs.section = intern(f->names, "mysec", 5);
    feats[0] = intern(f->names, "avx2", 4);
    feats[1] = intern(f->names, "fma", 3);
    fn.attrs.features = feats;
    fn.attrs.nfeatures = 2;
    s = emit_fn_attrs(&e, &fn);
    CHECK(s != NULL);
    CHECK(strstr(s, "inline") != NULL);
    CHECK(strstr(s, "__attribute__((noinline))") != NULL);
    CHECK(strstr(s, "__attribute__((cold))") != NULL);
    CHECK(strstr(s, "__attribute__((naked))") != NULL);
    CHECK(strstr(s, "__attribute__((interrupt))") != NULL);
    CHECK(strstr(s, "__attribute__((weak))") != NULL);
    CHECK(strstr(s, "__attribute__((used))") != NULL);
    CHECK(strstr(s, "__attribute__((section(\"mysec\")))") != NULL);
    CHECK(strstr(s, "__attribute__((target(\"avx2,fma\")))") != NULL);
    CHECK_EQ_INT(e.errors, 0);
    CHECK(e.nnotes >= 1);
    out = render(w);
    CHECK(strstr(out, "static const char") == NULL);
    free(out);
    tyfix_free(f);
}

static void test_hints_dropped(TyFix *f) {
    Cw *w;
    Emit e;
    CcInfo cc;
    HirDef fn;
    const char *s;

    setup(f, &w, &e, &cc);
    cc.fam = CC_MSVC;
    cc.name = "msvc";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "h", 1);
    fn.attrs.flags = PA_COLD | PA_HOT;
    s = emit_fn_attrs(&e, &fn);
    CHECK_EQ_STR(s, "");
    CHECK_EQ_INT(e.errors, 0);
    CHECK(e.nnotes >= 2);
    tyfix_free(f);
}

static void test_e410(TyFix *f) {
    Cw *w;
    Emit e;
    CcInfo cc;
    HirDef fn;
    const char *s;

    setup(f, &w, &e, &cc);
    cc.fam = CC_MSVC;
    cc.name = "msvc";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "g", 1);
    fn.attrs.flags = PA_NOINLINE;
    s = emit_fn_attrs(&e, &fn);
    CHECK_EQ_STR(s, "");
    CHECK(e.failed);
    CHECK_EQ_INT(e.errors, 1);
    CHECK(diags_count(f->diags, SEV_ERROR) >= 1);

    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "u", 1);
    fn.attrs.flags = PA_USED;
    e.failed = false;
    e.errors = 0;
    s = emit_fn_attrs(&e, &fn);
    CHECK_EQ_STR(s, "");
    CHECK(e.failed);
    /* CC_UNKNOWN: inline alone is C99 and accepted */
    cc.fam = CC_UNKNOWN;
    cc.name = "unknown";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "i", 1);
    fn.attrs.flags = PA_INLINE;
    e.failed = false;
    e.errors = 0;
    s = emit_fn_attrs(&e, &fn);
    CHECK_EQ_STR(s, "inline");
    CHECK(!e.failed);
    tyfix_free(f);
}


/* The full GNU-only set is refused per family (E410): every attribute that
   maps to a GCC/Clang __attribute__ and target_features.  cold and hot are
   hints and are dropped with a note on any family instead. */
static void test_family_table(TyFix *f) {
    static const struct { unsigned flag; const char *name; } gnu[] = {
        { PA_NOINLINE, "noinline" }, { PA_NAKED, "naked" },
        { PA_INTERRUPT, "interrupt" }, { PA_WEAK, "weak" },
        { PA_USED, "used" }
    };
    static const CcFamily fams[] = { CC_MSVC, CC_UNKNOWN };
    static const char *const famname[] = { "msvc", "unknown" };
    size_t fi, gi;

    for (fi = 0; fi < sizeof fams / sizeof fams[0]; fi++) {
        Cw *w;
        Emit e;
        CcInfo cc;
        HirDef fn;
        const char *s;
        Sym feat;

        setup(f, &w, &e, &cc);
        cc.fam = fams[fi];
        cc.name = (char *)famname[fi];
        for (gi = 0; gi < sizeof gnu / sizeof gnu[0]; gi++) {
            memset(&fn, 0, sizeof fn);
            fn.kind = DK_FN;
            fn.name = intern(f->names, gnu[gi].name, strlen(gnu[gi].name));
            fn.attrs.flags = gnu[gi].flag;
            e.failed = false;
            e.errors = 0;
            s = emit_fn_attrs(&e, &fn);
            CHECK_EQ_STR(s, "");
            CHECK(e.failed);
            CHECK_EQ_INT(e.errors, 1);
        }
        /* section and target_features are GNU extensions too */
        memset(&fn, 0, sizeof fn);
        fn.kind = DK_FN;
        fn.name = intern(f->names, "sec", 3);
        fn.attrs.section = intern(f->names, "mysec", 5);
        e.failed = false;
        e.errors = 0;
        s = emit_fn_attrs(&e, &fn);
        CHECK_EQ_STR(s, "");
        CHECK(e.failed);
        CHECK_EQ_INT(e.errors, 1);

        memset(&fn, 0, sizeof fn);
        fn.kind = DK_FN;
        fn.name = intern(f->names, "tf", 2);
        feat = intern(f->names, "avx2", 4);
        fn.attrs.features = &feat;
        fn.attrs.nfeatures = 1;
        e.failed = false;
        e.errors = 0;
        s = emit_fn_attrs(&e, &fn);
        CHECK_EQ_STR(s, "");
        CHECK(e.failed);
        CHECK_EQ_INT(e.errors, 1);

        /* inline is C99 and accepted; cold/hot are dropped hints with notes */
        memset(&fn, 0, sizeof fn);
        fn.kind = DK_FN;
        fn.name = intern(f->names, "hints", 5);
        fn.attrs.flags = PA_INLINE | PA_COLD | PA_HOT;
        e.failed = false;
        e.errors = 0;
        e.nnotes = 0;
        s = emit_fn_attrs(&e, &fn);
        CHECK_EQ_STR(s, "inline");
        CHECK(!e.failed);
        CHECK_EQ_INT(e.errors, 0);
        /* inline is an extension note; cold and hot follow as dropped hints */
        CHECK_EQ_INT((int)e.nnotes, 3);
        if (e.nnotes == 3) {
            CHECK_EQ_STR(e.notes[1].kind, "hint-dropped");
            CHECK_EQ_STR(e.notes[1].name, "cold");
            CHECK_EQ_STR(e.notes[2].kind, "hint-dropped");
            CHECK_EQ_STR(e.notes[2].name, "hot");
        }
        tyfix_free(f);
    }
}

static void test_clang_full(TyFix *f) {
    Cw *w;
    Emit e;
    CcInfo cc;
    HirDef fn;
    const char *s;

    setup(f, &w, &e, &cc);
    cc.fam = CC_CLANG;
    cc.name = "clang";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "all", 3);
    fn.attrs.flags = PA_INLINE | PA_NOINLINE | PA_COLD | PA_HOT | PA_WEAK |
                     PA_USED;
    s = emit_fn_attrs(&e, &fn);
    CHECK(strstr(s, "inline") != NULL);
    CHECK(strstr(s, "__attribute__((noinline))") != NULL);
    CHECK(strstr(s, "__attribute__((cold))") != NULL);
    CHECK(strstr(s, "__attribute__((hot))") != NULL);
    CHECK(strstr(s, "__attribute__((weak))") != NULL);
    CHECK(strstr(s, "__attribute__((used))") != NULL);
    CHECK(!e.failed);
    CHECK_EQ_INT(e.errors, 0);
    tyfix_free(f);
}

int main(void) {
    TyFix f;

    test_gnu_attrs(&f);
    test_hints_dropped(&f);
    test_e410(&f);
    test_family_table(&f);
    test_clang_full(&f);
    TEST_MAIN_END();
}
