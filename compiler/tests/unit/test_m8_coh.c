#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "base/diag.h"
#include "base/srcmap.h"
#include "driver/build.h"
#include "driver/link.h"

static void write_file_str(const char *path, const char *s) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    fputs(s, f);
    fclose(f);
}

int main(void) {
    char p1[128], p2[128];
    const char *paths[2];
    BuildPlan *plan;
    SrcMap *sm;
    Diags *d;
    LinkCtx lc;
    unsigned pid = (unsigned)getpid();

    snprintf(p1, sizeof p1, "/tmp/sc_m8_coh1_%u.crafti", pid);
    snprintf(p2, sizeof p2, "/tmp/sc_m8_coh2_%u.crafti", pid);
    paths[0] = p1;
    paths[1] = p2;

    /* Distinct implementations across units -> pass. */
    write_file_str(p1, "(sci 1 (implement Show Foo))\n");
    write_file_str(p2, "(sci 1 (implement Show Bar))\n");
    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_coh(&lc) == 0);
    assert(diags_count(d, SEV_ERROR) == 0);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    /* Duplicate implementation across two units -> E406 failure. */
    write_file_str(p1, "(sci 1 (implement Show Foo))\n");
    write_file_str(p2, "(sci 1 (implement Show Foo))\n");
    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_coh(&lc) == 1);
    assert(diags_count(d, SEV_ERROR) == 1);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    remove(p1);
    remove(p2);
    printf("test_m8_coh: PASS\n");
    return 0;
}
