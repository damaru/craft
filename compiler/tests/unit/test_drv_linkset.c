#include "harness.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "driver/link.h"
#include "driver/sumry.h"
#include "driver/target.h"
#include "sema/tcfg.h"

/* The linked set is selected bindings intersected with the capabilities used
   by the functions reachable from the entry point.  These tests build
   summaries directly and check the closure, the OS -> thread implication, the
   single fallback when a thread archive is missing, and the empty set. */

static void add_fn(Summary *s, const char *name, uint32_t caps,
                   const char *const *calls, size_t ncalls) {
    uint32_t c;
    size_t i;

    summary_fn(s, name);
    for (c = 0; c < (uint32_t)CAP_COUNT; c++)
        if (caps & (1u << c))
            summary_use(s, (Cap)c);
    for (i = 0; i < ncalls; i++)
        summary_call(s, calls[i]);
}

static void expect_empty(const LinkSet *s) {
    CHECK(!s->gc);
    CHECK(!s->thread);
    CHECK(!s->os);
    CHECK(!s->math);
    CHECK(s->thread_name == NULL);
    CHECK(s->os_name == NULL);
    CHECK(!s->fell_back);
}

static void set_ok(TargetCfg *c, const char *key, const char *val) {
    CHECK_EQ_INT(tcfg_set(c, key, val), 0);
}

/* Empty input and a summary with no reachable entry name both give the empty
   set, and a NULL output is rejected. */
static void test_empty(void) {
    TargetCfg c;
    LinkSet set;
    Arena *a = arena_new();
    Summary *s = summary_new(a);

    tcfg_host(&c);
    memset(&set, 0xff, sizeof set);
    CHECK(link_set_compute(NULL, 0, "main", &c, &set));
    expect_empty(&set);

    /* A function that is not the entry is unreachable. */
    add_fn(s, "other", 1u << CAP_GC, NULL, 0);
    memset(&set, 0xff, sizeof set);
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    expect_empty(&set);

    CHECK(!link_set_compute(NULL, 0, "main", &c, NULL));

    arena_free(a);
    target_free(&c);
}

/* Capabilities propagate through call edges, not through unrelated
   functions; leaf calls to foreign binding functions map by prefix. */
static void test_summaries_to_sets(void) {
    TargetCfg c;
    LinkSet set;
    Arena *a = arena_new();
    Summary *s = summary_new(a);
    static const char *const main_calls[] = { "helper", "sc_os_pid" };

    tcfg_host(&c);
    set_ok(&c, "gc-binding", "posix");
    set_ok(&c, "math-binding", "core-math");
    set_ok(&c, "thread-binding", "single");
    set_ok(&c, "os-binding", "posix");

    add_fn(s, "main", 0, main_calls, 2);
    add_fn(s, "helper", 1u << CAP_THREAD, NULL, 0);
    add_fn(s, "unused", (1u << CAP_GC) | (1u << CAP_MATH), NULL, 0);

    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    /* helper's CAP_THREAD and the sc_os_ leaf are reachable; unused is not. */
    CHECK(!set.gc);
    CHECK(!set.math);
    CHECK(set.thread);
    CHECK(set.os);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK_EQ_STR(set.os_name, "posix");
    CHECK(!set.fell_back);

    /* The leaf table used by the closure. */
    CHECK_EQ_INT(summary_leaf_cap("sc_os_pid"), CAP_OS);
    CHECK_EQ_INT(summary_leaf_cap("sc_fs_read"), CAP_FS);
    CHECK_EQ_INT(summary_leaf_cap("sc_proc_wait"), CAP_PROC);
    CHECK_EQ_INT(summary_leaf_cap("sc_net_send"), CAP_NET);
    CHECK_EQ_INT(summary_leaf_cap("sc_time_mono"), CAP_TIME);
    CHECK_EQ_INT(summary_leaf_cap("sc_gc_alloc"), CAP_GC);
    CHECK_EQ_INT(summary_leaf_cap("sc_math_sin"), CAP_MATH);
    CHECK_EQ_INT(summary_leaf_cap("sc_thread_init"), CAP_THREAD);
    CHECK_EQ_INT(summary_leaf_cap("plain_helper"), CAP_COUNT);

    /* The closure crosses unit summaries. */
    {
        Summary *u1 = summary_new(a);
        Summary *u2 = summary_new(a);
        static const char *const calls[] = { "helper" };
        const Summary *units[2];

        add_fn(u1, "main", 0, calls, 1);
        add_fn(u2, "helper", (1u << CAP_GC) | (1u << CAP_MATH), NULL, 0);
        units[0] = u1;
        units[1] = u2;
        target_free(&c);
        tcfg_host(&c);
        set_ok(&c, "gc-binding", "posix");
        set_ok(&c, "math-binding", "core-math");
        CHECK(link_set_compute(units, 2, "main", &c, &set));
        CHECK(set.gc);
        CHECK(set.math);
        CHECK(!set.thread);
        CHECK(!set.os);
    }

    /* A custom entry name selects only what it reaches. */
    {
        Summary *e = summary_new(a);
        add_fn(e, "entry", 1u << CAP_GC, NULL, 0);
        add_fn(e, "main", 1u << CAP_MATH, NULL, 0);
        target_free(&c);
        tcfg_host(&c);
        set_ok(&c, "gc-binding", "posix");
        set_ok(&c, "math-binding", "core-math");
        CHECK(link_set_compute((const Summary *const *)&e, 1, "entry", &c, &set));
        CHECK(set.gc);
        CHECK(!set.math);
        CHECK(link_set_compute((const Summary *const *)&e, 1, "main", &c, &set));
        CHECK(!set.gc);
        CHECK(set.math);
    }

    arena_free(a);
    target_free(&c);
}

/* Selected ∩ used: an unselected binding is never linked even when used. */
static void test_selection_intersection(void) {
    TargetCfg c;
    LinkSet set;
    Arena *a = arena_new();
    Summary *s = summary_new(a);

    add_fn(s, "main", (1u << CAP_GC) | (1u << CAP_MATH) |
                      (1u << CAP_THREAD) | (1u << CAP_OS), NULL, 0);
    tcfg_host(&c);
    set_ok(&c, "gc-binding", "none");
    set_ok(&c, "math-binding", "none");
    set_ok(&c, "thread-binding", "single");
    set_ok(&c, "os-binding", "posix");
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    CHECK(!set.gc);
    CHECK(!set.math);
    CHECK(set.thread);
    CHECK(set.os);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK_EQ_STR(set.os_name, "posix");

    /* A freestanding configuration selects no OS binding, so an OS use links
       no OS binding. */
    {
        Summary *os = summary_new(a);

        add_fn(os, "main", 1u << CAP_OS, NULL, 0);
        target_free(&c);
        tcfg_host(&c);
        set_ok(&c, "thread-binding", "single");
        set_ok(&c, "os-binding", "posix");
        c.hosted = false;
        CHECK(link_set_compute((const Summary *const *)&os, 1, "main", &c, &set));
        CHECK(!set.os);
    }

    target_free(&c);
    arena_free(a);
}

/* An OS binding implies a thread binding; with none selected, `single` is
   used. */
static void test_os_implies_thread(void) {
    TargetCfg c;
    LinkSet set;
    Arena *a = arena_new();
    Summary *s = summary_new(a);
    static const char *const calls[] = { "sc_os_pid" };

    add_fn(s, "main", 0, calls, 1);
    tcfg_host(&c);
    set_ok(&c, "thread-binding", "none");
    set_ok(&c, "os-binding", "posix");
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    CHECK(set.os);
    CHECK_EQ_STR(set.os_name, "posix");
    CHECK(set.thread);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK(set.fell_back);

    /* With an OS binding selected but no OS use, nothing is linked. */
    {
        Summary *plain = summary_new(a);

        add_fn(plain, "main", 0, NULL, 0);
        CHECK(link_set_compute((const Summary *const *)&plain, 1, "main", &c, &set));
        expect_empty(&set);
    }

    /* OS binding none: an OS use does not link the OS binding, but Q144
       still implies a thread binding when one is selected. */
    set_ok(&c, "os-binding", "none");
    set_ok(&c, "thread-binding", "single");
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    CHECK(!set.os);
    CHECK(set.os_name == NULL);
    CHECK(set.thread);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK(!set.fell_back);

    arena_free(a);
    target_free(&c);
}

/* A selected thread binding whose archive is not built falls back to
   `single`; an explicitly selected `single` does not count as a fallback. */
static void test_thread_fallback(void) {
    TargetCfg c;
    LinkSet set;
    Arena *a = arena_new();
    Summary *s = summary_new(a);

    add_fn(s, "main", 1u << CAP_THREAD, NULL, 0);

    tcfg_host(&c);
    set_ok(&c, "thread-binding", "single");
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    CHECK(set.thread);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK(!set.fell_back);
    target_free(&c);

    tcfg_host(&c);
    /* A PATH binding names a header directory; the archive's last path
       component names a file that does not exist, so the build must fall back
       to the single binding rather than fail.  The unique name keeps this
       true even if a real `posix` thread archive is later built. */
    set_ok(&c, "thread-binding", "/nonexistent/craft_thread_binding_absent");
    set_ok(&c, "os-binding", "none");
    CHECK(link_set_compute((const Summary *const *)&s, 1, "main", &c, &set));
    CHECK(set.thread);
    CHECK_EQ_STR(set.thread_name, "single");
    CHECK(set.fell_back);

    target_free(&c);
    arena_free(a);
}

int main(void) {
    test_empty();
    test_summaries_to_sets();
    test_selection_intersection();
    test_os_implies_thread();
    test_thread_fallback();
    TEST_MAIN_END()
}
