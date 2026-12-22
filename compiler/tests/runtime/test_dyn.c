#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "craft_dyn.h"
#include "craft_gc.h"

/* Minimal calloc GC shim for standalone runtime unit tests. */
void sc_gc_init(void) {}
void *sc_gc_alloc(size_t n) { void *p = calloc(1, n ? n : 1u); assert(p != NULL); return p; }
void *sc_gc_try_alloc(size_t n) { return calloc(1, n ? n : 1u); }
void *sc_gc_alloc_traced(size_t n) { return sc_gc_alloc(n); }
void *sc_gc_try_alloc_traced(size_t n) { return sc_gc_try_alloc(n); }
void sc_gc_free_traced(void *p) { free(p); }
void sc_gc_thread_register(void) {}
void sc_gc_thread_unregister(void) {}

static sc_dyn host_add_fn(const sc_dyn *args, size_t nargs, void *env) {
    (void)env;
    assert(nargs == 2);
    return sc_dyn_add(args[0], args[1]);
}

static void test_layout_and_primitives(void) {
    sc_dyn z;
    int64_t iv = 0;
    double dv = 0.0;
    const char *sp = NULL;
    size_t slen = 0;

    assert(sizeof(sc_dyn) == 16);
    memset(&z, 0, sizeof z);
    assert(z.tag == SC_DYN_NULL);
    assert(!sc_dyn_truthy(z));
    assert(!sc_dyn_truthy(sc_dyn_bool(0)));
    assert(sc_dyn_truthy(sc_dyn_bool(1)));
    assert(sc_dyn_truthy(sc_dyn_from_int(0)));
    assert(sc_dyn_truthy(sc_dyn_str_static("", 0)));

    assert(sc_dyn_try_int(sc_dyn_from_int(42), &iv) && iv == 42);
    assert(!sc_dyn_try_int(sc_dyn_from_float(42.0), &iv));
    assert(sc_dyn_try_f64(sc_dyn_from_int(42), &dv) && dv == 42.0);
    assert(sc_dyn_try_float(sc_dyn_float_text("3.25", 4), &dv) && dv == 3.25);
    assert(sc_dyn_try_str(sc_dyn_str_copy("hello", 5), &sp, &slen) && slen == 5 && strcmp(sp, "hello") == 0);
}

static void test_list_and_map(void) {
    sc_dyn l = sc_dyn_list_new();
    sc_dyn_list_t *lp = sc_dyn_as_list(l);
    sc_dyn m = sc_dyn_map_new();
    sc_dyn_map_t *mp = sc_dyn_as_map(m);
    sc_dyn v;
    int i;

    sc_dyn_list_push(lp, sc_dyn_from_int(10));
    sc_dyn_list_push(lp, sc_dyn_from_int(30));
    sc_dyn_list_insert_at(lp, 1, sc_dyn_from_int(20));
    assert(sc_dyn_list_len(lp) == 3);
    assert(sc_dyn_as_int(sc_dyn_list_get(lp, 1)) == 20);
    assert(sc_dyn_as_int(sc_dyn_list_remove(lp, 0)) == 10);
    assert(sc_dyn_list_len(lp) == 2 && sc_dyn_as_int(sc_dyn_list_get(lp, 0)) == 20);

    /* Insertion order + replace preserves position + remove preserves order */
    sc_dyn_map_set_str(mp, "b", 1, sc_dyn_from_int(1));
    sc_dyn_map_set_str(mp, "a", 1, sc_dyn_from_int(2));
    sc_dyn_map_set_str(mp, "c", 1, sc_dyn_from_int(3));
    sc_dyn_map_set_str(mp, "b", 1, sc_dyn_from_int(10));
    assert(sc_dyn_map_len(mp) == 3);
    assert(sc_dyn_as_int(sc_dyn_map_get(mp, "b", 1)) == 10);
    assert(sc_dyn_map_remove(mp, "a", 1, &v) && sc_dyn_as_int(v) == 2);
    {
        const char *k0 = NULL, *k1 = NULL;
        size_t l0 = 0, l1 = 0;
        sc_dyn_map_entry_at(mp, 0, &k0, &l0, NULL);
        sc_dyn_map_entry_at(mp, 1, &k1, &l1, NULL);
        assert(l0 == 1 && k0[0] == 'b');
        assert(l1 == 1 && k1[0] == 'c');
    }

    /* 10,000-key O(1) map lookup test (M10a Req 3) */
    {
        sc_dyn big = sc_dyn_map_new();
        sc_dyn_map_t *bm = sc_dyn_as_map(big);
        char key[32];
        for (i = 0; i < 10000; i++) {
            int n = snprintf(key, sizeof key, "key_%d", i);
            sc_dyn_map_set_str(bm, key, (size_t)n, sc_dyn_from_int(i));
        }
        assert(sc_dyn_map_len(bm) == 10000);
        for (i = 0; i < 10000; i += 97) {
            int n = snprintf(key, sizeof key, "key_%d", i);
            assert(sc_dyn_as_int(sc_dyn_map_get(bm, key, (size_t)n)) == i);
        }
    }
}

static void test_exact_eq_ord_and_arith(void) {
    /* Exact Int/Float comparison (M10a Req 5) */
    assert(sc_dyn_deep_eq(sc_dyn_from_int(42), sc_dyn_from_float(42.0)));
    assert(!sc_dyn_deep_eq(sc_dyn_from_int(INT64_C(9007199254740993)), sc_dyn_from_float(9007199254740992.0)));
    assert(!sc_dyn_deep_eq(sc_dyn_from_int(0), sc_dyn_from_float(NAN)));
    assert(!sc_dyn_deep_eq(sc_dyn_from_float(NAN), sc_dyn_from_float(NAN)));
    assert(sc_dyn_lt(sc_dyn_from_float(9007199254740992.0), sc_dyn_from_int(INT64_C(9007199254740993))));
    assert(sc_dyn_lt(sc_dyn_str_static("abc", 3), sc_dyn_str_static("abd", 3)));

    /* Wrapping i64 arithmetic + f64 promotion + Str concat */
    assert(sc_dyn_as_int(sc_dyn_add(sc_dyn_from_int(INT64_MAX), sc_dyn_from_int(1))) == INT64_MIN);
    assert(sc_dyn_as_float(sc_dyn_add(sc_dyn_from_int(2), sc_dyn_from_float(0.5))) == 2.5);
    {
        sc_dyn s = sc_dyn_add(sc_dyn_str_static("craf", 4), sc_dyn_str_static("t", 1));
        size_t len = 0;
        const char *p = sc_dyn_as_str(s, &len);
        assert(len == 5 && strcmp(p, "craft") == 0);
    }
}

static void test_host_vm_api(void) {
    sc_vm_t *vm = sc_vm_new();
    sc_dyn args[2];
    sc_dyn res;

    sc_vm_register(vm, "add", host_add_fn, NULL);
    args[0] = sc_dyn_int(vm, 19);
    args[1] = sc_dyn_int(vm, 23);
    res = sc_vm_call(vm, "add", args, 2);
    assert(sc_dyn_as_int(res) == 42);
    sc_vm_free(vm);
}

int main(void) {
    test_layout_and_primitives();
    test_list_and_map();
    test_exact_eq_ord_and_arith();
    test_host_vm_api();
    puts("PASS test_dyn");
    return 0;
}
