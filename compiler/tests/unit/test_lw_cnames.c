#include "harness.h"
#include "base/arena.h"
#include "lower/cnames.h"
#include "lower/mangle.h"

#include <stdio.h>
#include <string.h>

static const char *const kw37[] = {
    "_Bool", "_Complex", "_Imaginary", "auto", "break", "case", "char",
    "const", "continue", "default", "do", "double", "else", "enum",
    "extern", "float", "for", "goto", "if", "inline", "int", "long",
    "register", "restrict", "return", "short", "signed", "sizeof",
    "static", "struct", "switch", "typedef", "union", "unsigned", "void",
    "volatile", "while",
};

static bool in_std(const char *id) {
    size_t i;

    for (i = 0; cnames_std_always[i]; i++)
        if (strcmp(cnames_std_always[i], id) == 0)
            return true;
    return false;
}

static bool is_kw37(const char *id) {
    size_t i;

    for (i = 0; i < sizeof kw37 / sizeof kw37[0]; i++)
        if (strcmp(kw37[i], id) == 0)
            return true;
    return false;
}

static bool is_c_reserved_ident(const char *id) {
    return id[0] == '_' && (id[1] == '_' || (id[1] >= 'A' && id[1] <= 'Z'));
}

static void test_escapes(Arena *a) {
    CHECK(cname_reserved("int"));
    CHECK_EQ_STR(cname_escape(a, "int", NULL), "sc_Xint");

    CHECK(cname_reserved("sc_foo"));
    CHECK_EQ_STR(cname_escape(a, "sc_foo", NULL), "sc_Xsc_foo");

    CHECK(cname_reserved("_Foo"));
    CHECK_EQ_STR(cname_escape(a, "_Foo", NULL), "sc_X_Foo");

    CHECK(cname_reserved("__x"));
    CHECK_EQ_STR(cname_escape(a, "__x", NULL), "sc_X__x");

    CHECK(!cname_reserved("main"));
    CHECK_EQ_STR(cname_escape(a, "main", NULL), "main");

    CHECK(!cname_reserved("counter"));
    CHECK_EQ_STR(cname_escape(a, "counter", NULL), "counter");

    CHECK(!cname_reserved("foo_bar"));
    CHECK_EQ_STR(cname_escape(a, "foo_bar", NULL), "foo_bar");
}

static void test_keywords(Arena *a) {
    size_t i;

    CHECK_EQ_U64(sizeof kw37 / sizeof kw37[0], 37);
    for (i = 0; i < sizeof kw37 / sizeof kw37[0]; i++) {
        const char *e = cname_escape(a, kw37[i], NULL);

        CHECK(cname_reserved(kw37[i]));
        CHECK(strncmp(e, "sc_X", 4) == 0);
        CHECK_EQ_STR(e + 4, kw37[i]);
    }
}

static void test_nameset(Arena *a) {
    NameSet *hdr = nameset_new(a);
    NameSet *other = nameset_new(a);

    nameset_add(hdr, "errno");
    nameset_add(hdr, "my_header_name");
    nameset_add(hdr, "errno");

    nameset_add(other, "counter");

    CHECK(cname_reserved("errno"));
    CHECK_EQ_STR(cname_escape(a, "errno", hdr), "sc_Xerrno");

    CHECK(!cname_reserved("my_header_name"));
    CHECK(!in_std("my_header_name"));
    CHECK_EQ_STR(cname_escape(a, "my_header_name", NULL), "my_header_name");
    CHECK_EQ_STR(cname_escape(a, "my_header_name", hdr), "sc_Xmy_header_name");
    CHECK_EQ_STR(cname_escape(a, "my_header_name", other), "my_header_name");

    CHECK_EQ_STR(cname_escape(a, "counter", hdr), "counter");
    CHECK_EQ_STR(cname_escape(a, "counter", other), "sc_Xcounter");

    CHECK_EQ_STR(cname_escape(a, "int", hdr), "sc_Xint");
    CHECK_EQ_STR(cname_escape(a, "int", other), "sc_Xint");
}

/* A name set that grows past its first table keeps every name it interned
   before the rehash: the header-name set a unit fills from its `#include`s
   has one entry per declared name, so passing 24 is the normal case, not an
   edge case. */
static void test_nameset_grows(Arena *a) {
    enum { N = 200 };
    NameSet *hdr = nameset_new(a);
    char id[32], esc[40];
    size_t i;

    for (i = 0; i < N; i++) {
        snprintf(id, sizeof id, "hdr_macro_%03u", (unsigned)i);
        nameset_add(hdr, id);
    }
    /* re-adding is a no-op: a discarded-then-refilled table would let the
       duplicates below hide the loss, so check before and after. */
    for (i = 0; i < N; i++) {
        snprintf(id, sizeof id, "hdr_macro_%03u", (unsigned)i);
        snprintf(esc, sizeof esc, "sc_X%s", id);

        CHECK(!cname_reserved(id));
        CHECK_EQ_STR(cname_escape(a, id, hdr), esc);
        nameset_add(hdr, id);
    }
    for (i = 0; i < N; i++) {
        snprintf(id, sizeof id, "hdr_macro_%03u", (unsigned)i);
        snprintf(esc, sizeof esc, "sc_X%s", id);
        CHECK_EQ_STR(cname_escape(a, id, hdr), esc);
    }
    /* a name that was never added is still not escaped */
    CHECK_EQ_STR(cname_escape(a, "hdr_absent", hdr), "hdr_absent");
}

static void test_std_table(void) {
    size_t i, n = 0;

    CHECK(in_std("printf"));
    CHECK(in_std("malloc"));
    CHECK(in_std("size_t"));
    CHECK(in_std("INT32_MAX"));
    CHECK(in_std("errno"));

    CHECK(cname_reserved("printf"));
    CHECK(cname_reserved("malloc"));
    CHECK(cname_reserved("size_t"));
    CHECK(cname_reserved("INT32_MAX"));
    CHECK(cname_reserved("errno"));

    for (i = 0; cnames_std_always[i]; i++) {
        if (i != 0)
            CHECK(strcmp(cnames_std_always[i - 1], cnames_std_always[i]) < 0);
        n++;
    }
    CHECK(n > 0);
    CHECK(cnames_std_always[n] == NULL);
}

/* Mangled names are final C identifiers, so they never collide with a C
   keyword, a C reserved identifier or a name the included headers declare. */
static void test_mangled(Arena *a) {
    Mangler *m = mg_new(a);
    const char *nm[2];
    char out[128];
    size_t i;

    mg_reset(m);
    mg_unit_path(m, "main.craft");
    mg_comp(m, MK_FN, "int");
    nm[0] = mg_finish(m);
    CHECK_EQ_STR(nm[0], "sc_U4mainU5craftF3int");

    mg_reset(m);
    mg_helper(m, "div");
    mg_gen_begin(m);
    mg_arg_prim(m, "i32");
    mg_gen_end(m);
    nm[1] = mg_finish(m);
    CHECK_EQ_STR(nm[1], "sc_H3divGP3i32E");

    for (i = 0; i < 2; i++) {
        CHECK(!in_std(nm[i]));
        CHECK(!is_c_reserved_ident(nm[i]));
        CHECK(!is_kw37(nm[i]));

        CHECK(demangle(nm[i], out, sizeof out) > 0);
        CHECK(strcmp(out, nm[i]) != 0);
    }

    demangle(nm[0], out, sizeof out);
    CHECK_EQ_STR(out, "main.craft.int");
    demangle(nm[1], out, sizeof out);
    CHECK_EQ_STR(out, "div<i32>");
}

int main(void) {
    Arena *a = arena_new();

    test_escapes(a);
    test_keywords(a);
    test_nameset(a);
    test_nameset_grows(a);
    test_std_table();
    test_mangled(a);

    arena_free(a);
    TEST_MAIN_END()
}
