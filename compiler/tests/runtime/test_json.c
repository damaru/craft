#include <assert.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "craft_dyn.h"
#include "craft_gc.h"
#include "craft_json.h"

/* Minimal calloc GC shim for standalone runtime unit tests. */
void sc_gc_init(void) {}
void *sc_gc_alloc(size_t n) { void *p = calloc(1, n ? n : 1u); assert(p != NULL); return p; }
void *sc_gc_try_alloc(size_t n) { return calloc(1, n ? n : 1u); }
void *sc_gc_alloc_traced(size_t n) { return sc_gc_alloc(n); }
void *sc_gc_try_alloc_traced(size_t n) { return sc_gc_try_alloc(n); }
void sc_gc_free_traced(void *p) { free(p); }
void sc_gc_thread_register(void) {}
void sc_gc_thread_unregister(void) {}

static void test_parse_valid_and_edge_cases(void) {
    sc_dyn v;
    sc_json_err err;
    const char *src = "{\"b\":1,\"a\":[1,0,null,-9223372036854775808,\"\\uD83D\\uDE00\"],\"b\":2}";

    assert(sc_json_parse((const uint8_t *)src, strlen(src), NULL, &v, &err));
    assert(err.kind == SC_JSON_OK);
    {
        const sc_dyn_map_t *m = sc_dyn_as_map(v);
        const char *k0 = NULL;
        size_t kl0 = 0;
        sc_dyn a, emoji;
        size_t elen = 0;
        const char *ep;

        /* Duplicate key "b" keeps last value (2) at first position (0). */
        assert(sc_dyn_map_len(m) == 2);
        sc_dyn_map_entry_at(m, 0, &k0, &kl0, NULL);
        assert(kl0 == 1 && k0[0] == 'b');
        assert(sc_dyn_as_int(sc_dyn_map_get(m, "b", 1)) == 2);

        a = sc_dyn_map_get(m, "a", 1);
        assert(sc_dyn_as_int(sc_dyn_list_get(sc_dyn_as_list(a), 3)) == INT64_MIN);
        emoji = sc_dyn_list_get(sc_dyn_as_list(a), 4);
        ep = sc_dyn_as_str(emoji, &elen);
        /* U+1F600 -> F0 9F 98 80 */
        assert(elen == 4 && (uint8_t)ep[0] == 0xF0 && (uint8_t)ep[1] == 0x9F &&
               (uint8_t)ep[2] == 0x98 && (uint8_t)ep[3] == 0x80);
    }
}

static void test_parse_errors(void) {
    sc_dyn v;
    sc_json_err err;
    sc_json_parse_opts opts;

    /* BOM is not skipped -> UnexpectedChar at offset 0 */
    {
        const uint8_t bom[] = { 0xEF, 0xBB, 0xBF, '1' };
        assert(!sc_json_parse(bom, sizeof bom, NULL, &v, &err));
        assert(err.kind == SC_JSON_UNEXPECTED_CHAR && err.offset == 0);
    }
    /* Lone surrogate -> BadSurrogate */
    {
        const char *s = "\"\\uD800\"";
        assert(!sc_json_parse((const uint8_t *)s, strlen(s), NULL, &v, &err));
        assert(err.kind == SC_JSON_BAD_SURROGATE);
    }
    /* Invalid raw UTF-8 -> BadUtf8 */
    {
        const uint8_t bad[] = { '"', 0xFF, '"' };
        assert(!sc_json_parse(bad, sizeof bad, NULL, &v, &err));
        assert(err.kind == SC_JSON_BAD_UTF8);
    }
    /* Depth limit: max_depth == 0 means 1 */
    opts.max_depth = 0;
    opts.int_overflow = SC_JSON_OVERFLOW_FLOAT;
    assert(sc_json_parse((const uint8_t *)"[1]", 3, &opts, &v, &err));
    assert(!sc_json_parse((const uint8_t *)"[[1]]", 5, &opts, &v, &err));
    assert(err.kind == SC_JSON_TOO_DEEP);

    /* Overflowing int -> Float vs BadNumber */
    {
        const char *big = "99999999999999999999999";
        opts.max_depth = 16;
        opts.int_overflow = SC_JSON_OVERFLOW_FLOAT;
        assert(sc_json_parse((const uint8_t *)big, strlen(big), &opts, &v, &err));
        assert(v.tag == SC_DYN_FLOAT);
        assert(isfinite(v.v.f) && v.v.f > 0.0);
        opts.int_overflow = SC_JSON_OVERFLOW_ERROR;
        assert(!sc_json_parse((const uint8_t *)big, strlen(big), &opts, &v, &err));
        assert(err.kind == SC_JSON_BAD_NUMBER);
    }

    /* -> infinity is BadNumber; underflow gives signed zero; -0 is Int(0). */
    {
        assert(!sc_json_parse((const uint8_t *)"1e309", 5, NULL, &v, &err));
        assert(err.kind == SC_JSON_BAD_NUMBER && err.offset == 0);
        assert(!sc_json_parse((const uint8_t *)"-1e400", 6, NULL, &v, &err));
        assert(err.kind == SC_JSON_BAD_NUMBER);
        assert(sc_json_parse((const uint8_t *)"1e-400", 6, NULL, &v, &err));
        assert(v.tag == SC_DYN_FLOAT && v.v.f == 0.0);
        assert(sc_json_parse((const uint8_t *)"-1e-400", 7, NULL, &v, &err));
        assert(v.tag == SC_DYN_FLOAT && v.v.f == 0.0 &&
               (1.0 / v.v.f) < 0.0);
        assert(sc_json_parse((const uint8_t *)"-0", 2, NULL, &v, &err));
        assert(v.tag == SC_DYN_INT && v.v.i == 0);
        assert(sc_json_parse((const uint8_t *)"5e-324", 6, NULL, &v, &err));
        assert(v.tag == SC_DYN_FLOAT && v.v.f > 0.0);
        assert(sc_json_parse((const uint8_t *)"1.7976931348623157e308", 22, NULL, &v, &err));
        assert(v.tag == SC_DYN_FLOAT && isfinite(v.v.f));
    }

    /* Empty & trailing data */
    assert(!sc_json_parse((const uint8_t *)"   ", 3, NULL, &v, &err));
    assert(err.kind == SC_JSON_UNEXPECTED_EOF);
    assert(!sc_json_parse((const uint8_t *)"1 2", 3, NULL, &v, &err));
    assert(err.kind == SC_JSON_TRAILING_DATA);
}

static void test_write_and_errors(void) {
    char *out = NULL;
    size_t len = 0;
    sc_json_err err;
    sc_json_write_opts wopts;
    sc_dyn m = sc_dyn_map_new();

    sc_dyn_map_set_str(sc_dyn_as_map(m), "z", 1, sc_dyn_from_float(-0.0));
    sc_dyn_map_set_str(sc_dyn_as_map(m), "a", 1, sc_dyn_from_float(1.0));
    sc_dyn_map_set_str(sc_dyn_as_map(m), "s", 1, sc_dyn_str_static("\x01\n\"", 3));

    assert(sc_json_write(m, NULL, &out, &len, &err));
    assert(strcmp(out, "{\"z\":-0.0,\"a\":1.0,\"s\":\"\\u0001\\n\\\"\"}") == 0);
    free(out);

    /* Pretty print with indent = 2 */
    wopts.indent = 2;
    assert(sc_json_write(sc_dyn_list_new(), &wopts, &out, &len, &err));
    assert(strcmp(out, "[]") == 0);
    free(out);

    /* Non-finite float -> NotSerializable */
    assert(!sc_json_write(sc_dyn_from_float(NAN), NULL, &out, &len, &err));
    assert(err.kind == SC_JSON_NOT_SERIALIZABLE);

    /* Cycle detection */
    {
        sc_dyn cyc = sc_dyn_list_new();
        sc_dyn_list_push(sc_dyn_as_list(cyc), cyc);
        assert(!sc_json_write(cyc, NULL, &out, &len, &err));
        assert(err.kind == SC_JSON_CYCLE);
        free(out);
    }

    /* Partial prefix on a mid-value NotSerializable error. */
    {
        sc_dyn l = sc_dyn_list_new();
        sc_dyn_list_push(sc_dyn_as_list(l), sc_dyn_from_int(1));
        sc_dyn_list_push(sc_dyn_as_list(l), sc_dyn_from_float(NAN));
        assert(!sc_json_write(l, NULL, &out, &len, &err));
        assert(err.kind == SC_JSON_NOT_SERIALIZABLE);
        assert(len == 3 && out && memcmp(out, "[1,", 3) == 0);
        free(out);
    }

    /* Invalid UTF-8 in a DynStr is replaced with \ufffd. */
    {
        sc_dyn s = sc_dyn_str_copy("\xff", 1);
        assert(sc_json_write(s, NULL, &out, &len, &err));
        assert(strcmp(out, "\"\\ufffd\"") == 0);
        free(out);
    }

    /* JSON spellings: thresholds, -0.0, subnormal and max finite. */
    {
        struct { double x; const char *want; } cases[] = {
            { 1e-6, "0.000001" },
            { 1e-7, "1e-7" },
            { 1.5e-7, "1.5e-7" },
            { 1e20, "100000000000000000000.0" },
            { 1e21, "1e21" },
            { 5e-324, "5e-324" },
            { 1.7976931348623157e308, "1.7976931348623157e308" },
            { -0.0, "-0.0" }
        };
        size_t i;
        for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
            assert(sc_json_write(sc_dyn_from_float(cases[i].x), NULL, &out, &len, &err));
            assert(strcmp(out, cases[i].want) == 0);
            free(out);
        }
    }

    /* Result does not depend on LC_NUMERIC when a comma-decimal locale exists. */
    {
        static const char *names[] = { "de_DE.UTF-8", "de_DE.utf8",
                                       "fr_FR.UTF-8", "fr_FR.utf8" };
        size_t i;
        sc_dyn v;
        for (i = 0; i < sizeof names / sizeof names[0]; i++) {
            if (setlocale(LC_NUMERIC, names[i]) != NULL) {
                const uint8_t *t = (const uint8_t *)"[1.5,-2.25]";
                assert(sc_json_parse(t, strlen((const char *)t), NULL, &v, &err));
                assert(v.tag == SC_DYN_LIST);
                assert(sc_dyn_as_float(sc_dyn_list_get(sc_dyn_as_list(v), 0)) == 1.5);
                assert(sc_json_write(sc_dyn_from_float(1.5), NULL, &out, &len, &err));
                assert(strcmp(out, "1.5") == 0);
                free(out);
                setlocale(LC_NUMERIC, "C");
                break;
            }
        }
        setlocale(LC_NUMERIC, "C");
    }
}

int main(void) {
    test_parse_valid_and_edge_cases();
    test_parse_errors();
    test_write_and_errors();
    puts("PASS test_json");
    return 0;
}
