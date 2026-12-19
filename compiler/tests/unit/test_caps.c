#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "caps/caps.h"
#include "codes.h"
#include "diag.h"
#include "sir/intrin.h"
#include "srcmap.h"

static void test_names_and_selected(void) {
    Cap c = CAP_COUNT;
    TargetCfg cfg;

    assert(strcmp(cap_name(CAP_OS), "os") == 0);
    assert(strcmp(cap_name(CAP_C_SETJMP), "c_setjmp") == 0);
    assert(cap_parse("fs", 2, &c) && c == CAP_FS);
    assert(cap_parse("c_stdio", 7, &c) && c == CAP_C_STDIO);
    assert(!cap_parse("unknown", 7, &c));

    memset(&cfg, 0, sizeof cfg);
    /* Freestanding / none bindings */
    assert(caps_selected(&cfg) == (CAPB(CAP_THREAD) | CAPB(CAP_MATH)));

    cfg.os_binding = BIND_BUILTIN;
    cfg.gc_binding = BIND_BUILTIN;
    cfg.c_stdio = true;
    cfg.c_setjmp = true;
    assert((caps_selected(&cfg) & CAPS_FAMILIES) == CAPS_FAMILIES);
    assert((caps_selected(&cfg) & CAPB(CAP_GC)) != 0);
    assert((caps_selected(&cfg) & CAPB(CAP_C_STDIO)) != 0);
    assert((caps_selected(&cfg) & CAPB(CAP_C_SETJMP)) != 0);
    assert((caps_selected(&cfg) & CAPB(CAP_C_STDLIB)) == 0);
}

static void test_capmap(void) {
    assert(capmap_leaf("sc_os_cwd") == CAP_OS);
    assert(capmap_leaf("sc_fs_open") == CAP_FS);
    assert(capmap_leaf("sc_proc_spawn") == CAP_PROC);
    assert(capmap_leaf("sc_net_connect") == CAP_NET);
    assert(capmap_leaf("sc_time_now") == CAP_TIME);
    assert(capmap_leaf("sc_gc_alloc") == CAP_GC);
    assert(capmap_leaf("sc_math_sin") == CAP_MATH);
    assert(capmap_leaf("sc_mutex_lock") == CAP_THREAD);
    assert(capmap_leaf("setjmp") == CAP_C_SETJMP);
    assert(capmap_leaf("printf") == CAP_C_STDIO);
    assert(capmap_leaf("abort") == CAP_C_STDLIB);
    assert(capmap_leaf("clock") == CAP_C_TIME);
    assert(capmap_leaf("user_helper") == CAP_COUNT);

    assert(capmap_intrinsic(IN_GC_NEW) == CAPB(CAP_GC));
    assert(capmap_intrinsic(IN_SETJMP) == CAPB(CAP_C_SETJMP));
    assert(capmap_intrinsic(IN_TASK_START) == CAPB(CAP_THREAD));
    assert(capmap_intrinsic(IN_SLEEP) == CAPB(CAP_THREAD));
    assert(capmap_intrinsic(IN_TRAP) == 0);
}

static void test_close_scc_and_imported(void) {
    Arena *a = arena_new();
    Summary *imp = summary_new(a);
    Summary *u = summary_new(a);
    const Summary *imps[1];
    CapClose *cc;

    /* Imported unit: ext_net uses CAP_NET */
    summary_fn(imp, "ext_net");
    summary_use(imp, CAP_NET);

    /* Chain: a -> b -> c(CAP_FS) */
    summary_fn(u, "c");
    summary_use(u, CAP_FS);
    summary_fn(u, "b");
    summary_call(u, "c");
    summary_fn(u, "a");
    summary_call(u, "b");

    /* Mutual recursion SCC: r1 <-> r2, r2 calls ext_net and unknown_fn */
    summary_fn(u, "r1");
    summary_use(u, CAP_OS);
    summary_call(u, "r2");
    summary_fn(u, "r2");
    summary_call(u, "r1");
    summary_call(u, "ext_net");
    summary_call(u, "unknown_fn");

    /* Diamond: top -> (left, right) -> leaf(CAP_C_STDIO) */
    summary_fn(u, "leaf");
    summary_call(u, "printf");
    summary_fn(u, "left");
    summary_call(u, "leaf");
    summary_fn(u, "right");
    summary_call(u, "leaf");
    summary_fn(u, "top");
    summary_call(u, "left");
    summary_call(u, "right");

    imps[0] = imp;
    cc = caps_close(u, imps, 1, a);

    assert(caps_closed(cc, "c") == CAPB(CAP_FS));
    assert(caps_closed(cc, "b") == CAPB(CAP_FS));
    assert(caps_closed(cc, "a") == CAPB(CAP_FS));
    assert(caps_closed(cc, "r1") == (CAPB(CAP_OS) | CAPB(CAP_NET)));
    assert(caps_closed(cc, "r2") == (CAPB(CAP_OS) | CAPB(CAP_NET)));
    assert(caps_closed(cc, "top") == CAPB(CAP_C_STDIO));
    assert(caps_closed(cc, "missing") == 0);

    arena_free(a);
}

static void test_e214_messages(void) {
    SrcMap *sm = srcmap_new();
    Diags *dg = diags_new(sm);
    TargetCfg cfg;

    memset(&cfg, 0, sizeof cfg);
    cfg.name = "arm32-none";

    /* Family wins over target C cap */
    capmsg_e214(dg, (Pos){ 0, 0 }, "fs.open", CAPB(CAP_FS) | CAPB(CAP_C_STDIO), &cfg);
    assert(diags_count(dg, SEV_ERROR) == 1);

    capmsg_e214(dg, (Pos){ 0, 0 }, "gc.new", CAPB(CAP_GC), &cfg);
    assert(diags_count(dg, SEV_ERROR) == 2);

    capmsg_e214(dg, (Pos){ 0, 0 }, "c.printf", CAPB(CAP_C_STDIO), &cfg);
    assert(diags_count(dg, SEV_ERROR) == 3);

    diags_free(dg);
    srcmap_free(sm);
}

int main(void) {
    test_names_and_selected();
    test_capmap();
    test_close_scc_and_imported();
    test_e214_messages();
    puts("PASS test_caps");
    return 0;
}
