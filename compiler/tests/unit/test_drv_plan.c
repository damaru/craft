#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "base/codes.h"
#include "base/diag.h"
#include "base/diag_int.h"
#include "driver/build.h"
#include "driver/target.h"
#include "sema/fsutil.h"
#include "sema/interface.h"
#include "sema/resolve.h"
#include "sema/sci_doc.h"
#include "sema/sema.h"
#include "sema/tcfg.h"

/* The build plan over real source files and interfaces: import closure,
   dependency-first order, staleness propagation, E404 under --no-rebuild and
   E406 for an interface-only unit whose configuration changed.  The fake
   interfaces are written with the compiler's own sci_write so their source,
   import and configuration hashes are the ones sci_stale compares. */

typedef struct Fx {
    char dir[64];
    char *main_sc, *a_sc, *b_sc, *c_sc, *z_sc;
    char *main_sci, *a_sci, *b_sci, *c_sci;
} Fx;

static void putfile(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");

    CHECK(f != NULL);
    if (!f)
        return;
    fputs(text, f);
    fclose(f);
}

static char *sci_name(const char *sc) {
    size_t n = strlen(sc);
    char *p = xmalloc(n + 2);

    memcpy(p, sc, n);
    memcpy(p + n, "i", 2);            /* .sc -> .sci */
    return p;
}

static void fx_init(Fx *fx) {
    char tmpl[] = "/tmp/craft-plan-XXXXXX";
    char *dir;

    CHECK(mkdtemp(tmpl) != NULL);
    snprintf(fx->dir, sizeof fx->dir, "%s", tmpl);
    dir = fx->dir;
    fx->main_sc = fs_join(dir, "main.craft");
    fx->a_sc = fs_join(dir, "a.craft");
    fx->b_sc = fs_join(dir, "b.craft");
    fx->c_sc = fs_join(dir, "c.craft");
    fx->z_sc = fs_join(dir, "z.craft");
    fx->main_sci = sci_name(fx->main_sc);
    fx->a_sci = sci_name(fx->a_sc);
    fx->b_sci = sci_name(fx->b_sc);
    fx->c_sci = sci_name(fx->c_sc);

    /* main -> a -> b, main -> c; z is unrelated.  The imports are visited
       in source order, so the topological order is b, a, c, main. */
    putfile(fx->main_sc, "include(\"a.craft\");\ninclude(\"c.craft\");\nconst M: i32 = 1;\n");
    putfile(fx->a_sc, "include(\"b.craft\");\nconst A: i32 = 1;\n");
    putfile(fx->b_sc, "const B: i32 = 1;\n");
    putfile(fx->c_sc, "const C: i32 = 1;\n");
    putfile(fx->z_sc, "const Z: i32 = 1;\n");
}

static void fx_reset(Fx *fx) {
    putfile(fx->main_sc, "include(\"a.craft\");\ninclude(\"c.craft\");\nconst M: i32 = 1;\n");
    putfile(fx->a_sc, "include(\"b.craft\");\nconst A: i32 = 1;\n");
    putfile(fx->b_sc, "const B: i32 = 1;\n");
    putfile(fx->c_sc, "const C: i32 = 1;\n");
    putfile(fx->z_sc, "const Z: i32 = 1;\n");
}

static void fx_free(Fx *fx) {
    remove(fx->main_sc); remove(fx->main_sci);
    remove(fx->a_sc); remove(fx->a_sci);
    remove(fx->b_sc); remove(fx->b_sci);
    remove(fx->c_sc); remove(fx->c_sci);
    remove(fx->z_sc);
    rmdir(fx->dir);
    free(fx->main_sc); free(fx->a_sc); free(fx->b_sc); free(fx->c_sc); free(fx->z_sc);
    free(fx->main_sci); free(fx->a_sci); free(fx->b_sci); free(fx->c_sci);
}

/* Build fresh interfaces for every unit of the fixture.  Processing the root
   makes ensure_current write the imported units' interfaces; the root's own
   interface is then written the same way the compiler does. */
static bool make_interfaces(TargetCfg *cfg, Fx *fx) {
    SemaOpts so;
    Sema *s;
    HirUnit *u;
    FILE *f;
    int rc = 0;
    bool ok = false;

    memset(&so, 0, sizeof so);
    so.tcfg = cfg;
    s = sema_new(&so);
    u = sema_load_main(s, fx->main_sc);
    if (u && unit_process(s, u) == 0 && diags_count(s->diags, SEV_ERROR) == 0) {
        f = fopen(fx->main_sci, "wb");
        if (f) {
            rc = sci_write(s, u, f);
            if (fclose(f) != 0)
                rc = 1;
        } else {
            rc = 2;
        }
        ok = rc == 0;
    }
    sema_free(s);
    return ok;
}

static Sema *new_sema(TargetCfg *cfg, bool no_rebuild) {
    SemaOpts so;

    memset(&so, 0, sizeof so);
    so.tcfg = cfg;
    so.no_rebuild = no_rebuild;
    return sema_new(&so);
}

static bool ends_with(const char *s, const char *suffix) {
    size_t a = strlen(s), b = strlen(suffix);

    return a >= b && strcmp(s + a - b, suffix) == 0;
}

static unsigned first_code(Sema *s) {
    for (size_t i = 0; i < s->diags->n; i++)
        if (s->diags->v[i].sev == SEV_ERROR)
            return s->diags->v[i].code;
    return 0;
}

static bool has_error(Sema *s, unsigned code, const char *needle) {
    for (size_t i = 0; i < s->diags->n; i++) {
        Diag *d = &s->diags->v[i];

        if (d->sev != SEV_ERROR || d->code != code)
            continue;
        if (!needle || (d->msg && strstr(d->msg, needle)))
            return true;
    }
    return false;
}

static void test_closure_order(TargetCfg *cfg, Fx *fx) {
    Sema *s = new_sema(cfg, false);
    BuildPlan *p;

    CHECK(make_interfaces(cfg, fx));
    p = build_plan_new(s, fx->main_sc);
    CHECK(p != NULL);
    if (!p) {
        fprintf(stderr, "plan failed with %zu errors (code %u)\n",
                diags_count(s->diags, SEV_ERROR), first_code(s));
        sema_free(s);
        return;
    }
    CHECK_EQ_INT((int)build_plan_count(p), 4);
    if (build_plan_count(p) == 4) {
        CHECK_EQ_STR(build_plan_name(p, 0), "b");
        CHECK_EQ_STR(build_plan_name(p, 1), "a");
        CHECK_EQ_STR(build_plan_name(p, 2), "c");
        CHECK_EQ_STR(build_plan_name(p, 3), "main");
        CHECK(ends_with(build_plan_source(p, 0), "/b.craft"));
        CHECK(ends_with(build_plan_source(p, 1), "/a.craft"));
        CHECK(ends_with(build_plan_source(p, 2), "/c.craft"));
        CHECK(build_plan_has_source(p, 0));
        CHECK(build_plan_has_source(p, 3));
        for (size_t i = 0; i < 4; i++) {
            CHECK_EQ_INT(build_plan_state(p, i), BUILD_UNIT_CURRENT);
            CHECK_EQ_INT(build_plan_why(p, i), SW_NONE);
            CHECK(!build_plan_propagated(p, i));
        }
        CHECK(ends_with(build_plan_iface(p, 0), "/b.crafti"));
    }
    for (size_t i = 0; i < build_plan_count(p); i++)
        CHECK(strstr(build_plan_rel(p, i) ? build_plan_rel(p, i) : "", "z.craft") == NULL);
    build_plan_free(p);
    sema_free(s);
}

static void test_propagation(TargetCfg *cfg, Fx *fx) {
    Sema *s;
    BuildPlan *p;
    size_t b = 0, a = 0, c = 0, m = 0, i;

    CHECK(make_interfaces(cfg, fx));
    putfile(fx->b_sc, "const B: i32 = 2;\n");
    s = new_sema(cfg, false);
    p = build_plan_new(s, fx->main_sc);
    CHECK(p != NULL);
    if (!p) {
        fprintf(stderr, "propagation plan failed with code %u\n", first_code(s));
        sema_free(s);
        return;
    }
    for (i = 0; i < build_plan_count(p); i++) {
        const char *n = build_plan_name(p, i);

        if (n && strcmp(n, "b") == 0) b = i;
        else if (n && strcmp(n, "a") == 0) a = i;
        else if (n && strcmp(n, "c") == 0) c = i;
        else if (n && strcmp(n, "main") == 0) m = i;
    }
    /* b's source changed: rebuilt directly. */
    CHECK_EQ_INT(build_plan_state(p, b), BUILD_UNIT_REBUILD);
    CHECK_EQ_INT(build_plan_why(p, b), SW_SRC);
    CHECK(!build_plan_propagated(p, b));
    /* a includes b: its own interface check sees the changed included source. */
    CHECK_EQ_INT(build_plan_state(p, a), BUILD_UNIT_REBUILD);
    CHECK_EQ_INT(build_plan_why(p, a), SW_INCLUDE);
    CHECK(!build_plan_propagated(p, a));
    CHECK(strcmp(build_plan_why_what(p, a), "b.craft") == 0);
    /* c is unrelated and stays current. */
    CHECK_EQ_INT(build_plan_state(p, c), BUILD_UNIT_CURRENT);
    CHECK_EQ_INT(build_plan_why(p, c), SW_NONE);
    /* main is current against its own interface but becomes stale because
       its dependency a is rebuilt. */
    CHECK_EQ_INT(build_plan_state(p, m), BUILD_UNIT_REBUILD);
    CHECK(build_plan_propagated(p, m));
    CHECK_EQ_INT(build_plan_why(p, m), SW_IMPORT);
    CHECK(strcmp(build_plan_why_what(p, m), "a.craft") == 0);
    build_plan_free(p);
    sema_free(s);
    putfile(fx->b_sc, "const B: i32 = 1;\n");
}

static void test_no_rebuild(TargetCfg *cfg, Fx *fx) {
    Sema *s;
    BuildPlan *p;

    CHECK(make_interfaces(cfg, fx));
    putfile(fx->b_sc, "const B: i32 = 3;\n");
    s = new_sema(cfg, true);
    p = build_plan_new(s, fx->main_sc);
    CHECK(p == NULL);
    CHECK(has_error(s, E_404, "--no-rebuild"));
    CHECK(has_error(s, E_404, "b.craft"));
    build_plan_free(p);
    sema_free(s);
    putfile(fx->b_sc, "const B: i32 = 1;\n");
}

static void test_unrebuildable_cfg(TargetCfg *cfg, Fx *fx) {
    Sema *s;
    BuildPlan *p;

    CHECK(make_interfaces(cfg, fx));
    remove(fx->c_sc);
    CHECK_EQ_INT(tcfg_set(cfg, "debug", "true"), 0);
    s = new_sema(cfg, false);
    p = build_plan_new(s, fx->main_sc);
    CHECK(p == NULL);
    CHECK(has_error(s, E_406, "c.craft"));
    CHECK(has_error(s, E_406, "configuration"));
    build_plan_free(p);
    sema_free(s);
    CHECK_EQ_INT(tcfg_set(cfg, "debug", "false"), 0);
    putfile(fx->c_sc, "const C: i32 = 1;\n");
}

static void test_unrebuildable_version(TargetCfg *cfg, Fx *fx) {
    Sema *s;
    BuildPlan *p;
    const char *bad = "(sci 999)\n";

    CHECK(make_interfaces(cfg, fx));
    remove(fx->c_sc);
    putfile(fx->c_sci, bad);
    s = new_sema(cfg, false);
    p = build_plan_new(s, fx->main_sc);
    CHECK(p == NULL);
    /* An interface-only unit with no source and a stale version cannot be
       rebuilt: E404 names the missing source. */
    CHECK(has_error(s, E_404, "c.craft"));
    build_plan_free(p);
    sema_free(s);
    putfile(fx->c_sc, "const C: i32 = 1;\n");
}

int main(void) {
    TargetCfg cfg;
    Fx fx;

    tcfg_host(&cfg);
    fx_init(&fx);

    test_closure_order(&cfg, &fx);
    fx_reset(&fx);
    test_propagation(&cfg, &fx);
    fx_reset(&fx);
    test_no_rebuild(&cfg, &fx);
    fx_reset(&fx);
    test_unrebuildable_cfg(&cfg, &fx);
    fx_reset(&fx);
    test_unrebuildable_version(&cfg, &fx);

    fx_free(&fx);
    target_free(&cfg);
    TEST_MAIN_END()
}
