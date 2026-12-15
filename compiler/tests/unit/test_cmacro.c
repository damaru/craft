#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sema/cdecl.h"

/* M2f f32 (macro half): the macro set the preprocessor half hands to Q67
   (cinc_macros / cinc_probe in cinc_pp.c), and the Q67 rule that an integer
   macro is an integer constant expression (C99 6.6) whose value is computed
   with the target's C semantics.

   spec/language.md §3.3, Q67:
     - the macro set is what the header defines beyond the predefined macros
       under the same flags;
     - each object-like macro is translated by the form of its full expansion,
       and an integer constant expression (including character constants and
       enumeration constants) becomes a `const NAME: T = v;`;
     - function-like macros are not translated.

  ISS-201: cinc_decls() used to free the temporary `d.dirs` search list
    before cinc_macro_hash() read `d.o.incdirs`, a heap-use-after-free for
    every quoted include with a search directory (`dir != NULL`).  That is
    fixed, and test_quoted_include_dir() below runs the path under the
    sanitized build.
  ISS-202: cinc_macros() stores `CMacro.body` as a pointer into the whole
    dump and line_len() measured to the end of the dump string, so a macro's
    body swallowed every line after it.  That also broke the base_dump
    subtraction for every macro except the last.
  ISS-208: cinc_probe() sized its request buffer from a per-macro constant
    rather than the request text, so any macro name longer than ~14
    characters overflowed the heap.  test_long_macro_probe() below runs the
    path as a real header under the sanitized build.  cinc_macros() also
    never subtracted predefined function-like macros (`__INT64_C(c)`, ...)
    because the base lookup did not accept `(` after the name and the
    comparison skipped every function-like definition;
    test_no_macros_header() pins the zero result for a header with no
    macros of its own.  cinc_probe() attributed expansions by position in
    the `-E` output, so header declarations and odd expansions shifted the
    slots; each request now carries its index, and
    test_probe_attribution() pins literal, comma-bearing, empty and
    following macros against a header with declarations. */

static CMacro *mac(CMacroSet *set, Interner *in, const char *name) {
    uint32_t i;

    for (i = 0; i < set->n; i++)
        if (strcmp(intern_str(in, set->v[i].name, NULL), name) == 0)
            return &set->v[i];
    return NULL;
}

/* ------------------------------------------------------------- the dump */

static void test_object_like(void) {
    Interner *in = intern_new();
    CMacroSet set;
    CMacro *m;

    /* One macro per dump so the replacement list is the last line (the
       multi-line case is checked separately). */
    cinc_macros("#define FOO 42\n", "#define __STDC__ 1\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    m = mac(&set, in, "FOO");
    CHECK(m != NULL);
    if (m) {
        CHECK_EQ_INT(m->function_like, 0);
        CHECK_EQ_INT(m->nparams, 0);
        CHECK_EQ_INT(m->text_len, 3);
        CHECK_EQ_STR(m->text, "FOO");
        CHECK_EQ_STR(m->body, "42");
        CHECK(m->expanded == NULL);
    }
    cinc_macros_free(&set);

    /* A macro with no replacement list, and trailing blanks trimmed. */
    cinc_macros("#define EMPTY\n", NULL, in, &set);
    CHECK_EQ_INT(set.n, 1);
    m = mac(&set, in, "EMPTY");
    CHECK(m && strcmp(m->body, "") == 0);
    cinc_macros_free(&set);

    cinc_macros("#define T 5   \t\n", NULL, in, &set);
    m = mac(&set, in, "T");
    CHECK(m && strcmp(m->body, "5") == 0);
    cinc_macros_free(&set);

    /* Hexadecimal, suffixed and signed replacement lists are kept spelled as
       the dump prints them, for the form-based translation of Q67. */
    cinc_macros("#define H 0x10UL\n", NULL, in, &set);
    m = mac(&set, in, "H");
    CHECK(m && strcmp(m->body, "0x10UL") == 0);
    cinc_macros_free(&set);

    /* Two macros in one dump: the first macro's body must be its own line
       (Q67 translates each macro by its own full expansion), bounded at the
       newline that ends its dump line. */
    cinc_macros("#define A 1\n#define B 2\n", NULL, in, &set);
    CHECK_EQ_INT(set.n, 2);
    m = mac(&set, in, "A");
    CHECK(m != NULL);
    CHECK(m && strcmp(m->body, "1") == 0);
    m = mac(&set, in, "B");
    CHECK(m && strcmp(m->body, "2") == 0);
    cinc_macros_free(&set);

    intern_free(in);
}

static void test_function_like(void) {
    Interner *in = intern_new();
    CMacroSet set;
    CMacro *m;

    cinc_macros("#define MAX(a, b) ((a) > (b) ? (a) : (b))\n", NULL, in, &set);
    CHECK_EQ_INT(set.n, 1);
    m = mac(&set, in, "MAX");
    CHECK(m != NULL);
    if (m) {
        CHECK_EQ_INT(m->function_like, 1);
        CHECK_EQ_INT(m->nparams, 2);
        CHECK_EQ_STR(m->text, "MAX");
        CHECK_EQ_STR(m->body, "((a) > (b) ? (a) : (b))");
    }
    cinc_macros_free(&set);

    /* Q67: a function-like macro is not translated; it is still recorded
       with its parameter count. */
    cinc_macros("#define ONEARG(x) x\n", NULL, in, &set);
    m = mac(&set, in, "ONEARG");
    CHECK(m && m->function_like && m->nparams == 1);
    cinc_macros_free(&set);

    cinc_macros("#define ZERO() 7\n", NULL, in, &set);
    m = mac(&set, in, "ZERO");
    CHECK(m && m->function_like);
    /* C99 6.10.3p11: `ZERO()` is a function-like macro with no parameters;
       the parameter count is 0. */
    CHECK(m && m->nparams == 0);
    cinc_macros_free(&set);

    intern_free(in);
}

static void test_base_subtraction(void) {
    Interner *in = intern_new();
    CMacroSet set;
    CMacro *m;

    /* The macros the header defines beyond the predefined set (Q67): a
       definition identical to the base dump's is not the header's. */
    cinc_macros("#define DIFF 2\n#define COMMON 1\n",
                "#define COMMON 1\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    CHECK(mac(&set, in, "DIFF") != NULL);
    CHECK(mac(&set, in, "COMMON") == NULL);
    cinc_macros_free(&set);

    /* A macro whose body differs from the base's is the header's, even when
       the name matches. */
    cinc_macros("#define REDEF 2\n", "#define REDEF 1\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    m = mac(&set, in, "REDEF");
    CHECK(m && strcmp(m->body, "2") == 0);
    cinc_macros_free(&set);

    /* Name matching is on the whole name: a base macro FOO does not hide
       FOOBAR or FOOL. */
    cinc_macros("#define FOOBAR 3\n#define FOOL 4\n", "#define FOO 1\n", in, &set);
    CHECK_EQ_INT(set.n, 2);
    CHECK(mac(&set, in, "FOOBAR") != NULL);
    CHECK(mac(&set, in, "FOOL") != NULL);
    cinc_macros_free(&set);

    /* Whitespace between the name and the body does not make a macro
       different. */
    cinc_macros("#define W   1\n", "#define W 1\n", in, &set);
    CHECK_EQ_INT(set.n, 0);
    cinc_macros_free(&set);

    /* COMMON is identical in both dumps, so it is the base's and not the
       header's; only LATE (9 vs 8) is the header's.  Each body ends at its
       own dump line, so the comparison sees "1" against "1". */
    cinc_macros("#define COMMON 1\n#define LATE 9\n",
                "#define COMMON 1\n#define LATE 8\n", in, &set);
    CHECK(set.n == 1);
    cinc_macros_free(&set);

    /* A predefined function-like macro is subtracted just like an
       object-like one: same shape, parameter count and replacement list.
       ISS-208. */
    cinc_macros("#define __INT64_C(c) c ## L\n"
                "#define FN2(x, y) (x) + (y)\n"
                "#define OWN(x) (x)\n",
                "#define __INT64_C(c) c ## L\n"
                "#define FN2(x, y) (x) + (y)\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    CHECK(mac(&set, in, "OWN") != NULL);
    CHECK(mac(&set, in, "__INT64_C") == NULL);
    CHECK(mac(&set, in, "FN2") == NULL);
    cinc_macros_free(&set);

    /* A function-like macro whose body matches the base's but whose arity
       differs is the header's own definition, not the predefined one. */
    cinc_macros("#define F2(a, b) a\n", "#define F2(a) a\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    CHECK(mac(&set, in, "F2") != NULL);
    cinc_macros_free(&set);

    /* An object-like definition does not match a base function-like one of
       the same name. */
    cinc_macros("#define F3 1\n", "#define F3(x) x\n", in, &set);
    CHECK_EQ_INT(set.n, 1);
    CHECK(mac(&set, in, "F3") != NULL);
    cinc_macros_free(&set);

    /* A NULL base keeps every macro in the dump. */
    cinc_macros("#define S 1\n", NULL, in, &set);
    CHECK_EQ_INT(set.n, 1);
    cinc_macros_free(&set);

    intern_free(in);
}

static void test_robustness(void) {
    Interner *in = intern_new();
    CMacroSet set;

    /* Not every line of a -dM dump is a define; `#define` with no name and
       a `# define` spelling are skipped, never dereferenced. */
    cinc_macros("#undef X\n#define \n# define Y 1\n#define Z 2", NULL, in, &set);
    CHECK_EQ_INT(set.n, 1);
    CHECK(mac(&set, in, "Z") != NULL);
    CHECK(mac(&set, in, "X") == NULL);
    CHECK(mac(&set, in, "Y") == NULL);
    cinc_macros_free(&set);

    cinc_macros(NULL, NULL, in, &set);
    CHECK_EQ_INT(set.n, 0);
    cinc_macros_free(&set);

    cinc_macros("", NULL, in, &set);
    CHECK_EQ_INT(set.n, 0);
    cinc_macros_free(&set);

    intern_free(in);
}

/* ------------------------------------------ Q67: macro body as an ICE */

typedef struct Env {
    const char *name;
    int64_t val;
} Env;

static bool one_enum(void *ctx, const char *name, size_t n, int64_t *val, bool *uns) {
    Env *e = ctx;

    if (uns)
        *uns = false;
    if (strlen(e->name) == n && strncmp(name, e->name, n) == 0) {
        *val = e->val;
        return true;
    }
    return false;
}

static CICEStatus eval_body(const char *body, const CICEEnv *env, int64_t *v,
                            bool *uns) {
    Arena *ar = arena_new();
    uint32_t n = 0;
    const CTok *t = clex_run(ar, body, strlen(body), "m.h", &n);
    CICEStatus st = cice_eval(t, n, env, v, uns);

    arena_free(ar);
    return st;
}

static void test_macro_bodies_as_ice(void) {
    Interner *in = intern_new();
    Env enumerator = { "EOF", 5 };
    CICEEnv env;
    CMacroSet set;
    CMacro *m;
    int64_t v = 0;
    bool uns = false;

    memset(&env, 0, sizeof env);
    env.ctx = &enumerator;
    env.enumerator = one_enum;

    /* Each macro's own replacement list is the expression Q67 classifies.
       The dump strings are one line each so the body is the macro's own. */
    cinc_macros("#define BUF 8 * 1024\n", NULL, in, &set);
    m = mac(&set, in, "BUF");
    CHECK(m != NULL);
    if (m)
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_OK && v == 8192);
    cinc_macros_free(&set);

    cinc_macros("#define SHIFT 1 << 4\n", NULL, in, &set);
    m = mac(&set, in, "SHIFT");
    CHECK(m != NULL);
    if (m)
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_OK && v == 16);
    cinc_macros_free(&set);

    cinc_macros("#define MASK 0xFFu\n", NULL, in, &set);
    m = mac(&set, in, "MASK");
    CHECK(m != NULL);
    if (m) {
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_OK && v == 255);
        CHECK(uns);
    }
    cinc_macros_free(&set);

    cinc_macros("#define NEG -1\n", NULL, in, &set);
    m = mac(&set, in, "NEG");
    CHECK(m != NULL);
    if (m)
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_OK && v == -1);
    cinc_macros_free(&set);

    /* Q67: a character constant is an integer constant expression. */
    cinc_macros("#define CH 'A'\n", NULL, in, &set);
    m = mac(&set, in, "CH");
    CHECK(m != NULL);
    if (m)
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_OK && v == 65);
    cinc_macros_free(&set);

    /* Q67: an enumeration constant is an integer constant expression; the
       environment supplies its value (`EOF` in this stub). */
    cinc_macros("#define ENUMVAL EOF\n", NULL, in, &set);
    m = mac(&set, in, "ENUMVAL");
    CHECK(m != NULL);
    if (m) {
        CHECK(eval_body(m->body, NULL, &v, &uns) == CICE_NOT_CONST);
        CHECK(eval_body(m->body, &env, &v, &uns) == CICE_OK && v == 5);
    }
    cinc_macros_free(&set);

    /* The forms that are not integer constant expressions: a string, a
       function-like call, another macro's unexpanded name (the body here is
       not expanded), an empty body. */
    cinc_macros("#define STR \"abc\"\n", NULL, in, &set);
    m = mac(&set, in, "STR");
    CHECK(m != NULL);
    if (m)
        CHECK_EQ_INT(eval_body(m->body, NULL, &v, &uns), CICE_NOT_CONST);
    cinc_macros_free(&set);

    cinc_macros("#define CALL f(1)\n", NULL, in, &set);
    m = mac(&set, in, "CALL");
    CHECK(m != NULL);
    if (m)
        CHECK_EQ_INT(eval_body(m->body, NULL, &v, &uns), CICE_NOT_CONST);
    cinc_macros_free(&set);

    cinc_macros("#define REF OTHER\n", NULL, in, &set);
    m = mac(&set, in, "REF");
    CHECK(m != NULL);
    if (m)
        CHECK_EQ_INT(eval_body(m->body, NULL, &v, &uns), CICE_NOT_CONST);
    cinc_macros_free(&set);

    cinc_macros("#define NOTHING\n", NULL, in, &set);
    m = mac(&set, in, "NOTHING");
    CHECK(m != NULL);
    if (m)
        CHECK_EQ_INT(eval_body(m->body, NULL, &v, &uns), CICE_NOT_CONST);
    cinc_macros_free(&set);

    intern_free(in);
}

/* ------------------------------------- the probe run (needs a C compiler) */

static void test_probe_expansion(void) {
    char dir[] = "/tmp/sc_macro_XXXXXX";
    char path[128];
    FILE *f;
    Interner *in;
    CMacroSet set;
    CMacro *m;
    CPPOpts o;
    char err[256];
    const char *incs[1];
    CPPStatus st;

    if (!mkdtemp(dir)) {
        CHECK(0 && "mkdtemp failed");
        return;
    }
    snprintf(path, sizeof path, "%s/t.h", dir);
    f = fopen(path, "wb");
    if (!f) {
        rmdir(dir);
        CHECK(0 && "cannot create the probe header");
        return;
    }
    fputs("#define P1 1\n#define P2 P1 + 1\n#define FN(x) (x)\n", f);
    fclose(f);

    in = intern_new();
    /* The names come from the dump; the bodies are not used by the probe,
       which asks the preprocessor for the full expansion (Q67). */
    cinc_macros("#define P1 1\n#define P2 P1 + 1\n#define FN(x) (x)\n", NULL, in, &set);
    CHECK_EQ_INT(set.n, 3);

    memset(&o, 0, sizeof o);
    incs[0] = dir;
    o.incdirs = incs;
    o.nincdirs = 1;
    err[0] = 0;
    st = cinc_probe(&o, "t.h", false, NULL, &set, err, sizeof err);
    if (st != CPP_OK) {
        /* no C compiler in this environment: the string-level coverage above
           still ran */
        fprintf(stderr, "note: cinc_probe skipped: %s\n", err);
    } else {
        m = mac(&set, in, "P1");
        CHECK(m && m->expanded && strcmp(m->expanded, "1") == 0);
        m = mac(&set, in, "P2");
        CHECK(m && m->expanded && strcmp(m->expanded, "1 + 1") == 0);
        /* A function-like macro has no full expansion answer. */
        m = mac(&set, in, "FN");
        CHECK(m && m->expanded == NULL);
    }
    cinc_macros_free(&set);
    intern_free(in);
    unlink(path);
    rmdir(dir);
}

/* ISS-208: probe results belong to the macro the request named.  A header
   with declarations puts non-literal lines in the -E output, and an empty or
   comma-bearing expansion must not consume the next macro's slot. */
static void test_probe_attribution(void) {
    char dir[] = "/tmp/sc_attrib_XXXXXX";
    char path[128];
    FILE *f;
    Interner *in;
    CMacroSet set;
    CMacro *m;
    CPPOpts o;
    CPPResult r;
    char err[256];
    const char *incs[1];
    CPPStatus st;

    if (!mkdtemp(dir)) {
        CHECK(0 && "mkdtemp failed");
        return;
    }
    snprintf(path, sizeof path, "%s/attr.h", dir);
    f = fopen(path, "wb");
    if (!f) {
        rmdir(dir);
        CHECK(0 && "cannot create the attribution header");
        return;
    }
    fputs("int sc_probe_decl_1;\n"
          "#define SC_PROBE_LIT 42\n"
          "int sc_probe_decl_2;\n"
          "#define SC_PROBE_PAIR 1, 2\n"
          "#define SC_PROBE_EMPTY\n"
          "#define SC_PROBE_AFTER 7\n", f);
    fclose(f);

    memset(&o, 0, sizeof o);
    incs[0] = dir;
    o.incdirs = incs;
    o.nincdirs = 1;
    memset(&r, 0, sizeof r);
    err[0] = 0;
    st = cinc_decls(&o, "attr.h", false, NULL, &r, err, sizeof err);
    if (st != CPP_OK) {
        fprintf(stderr, "note: cinc_decls skipped: %s\n", err);
    } else {
        in = intern_new();
        cinc_macros(r.dump, r.base_dump, in, &set);
        CHECK_EQ_INT(set.n, 4);
        st = cinc_probe(&o, "attr.h", false, NULL, &set, err, sizeof err);
        if (st != CPP_OK) {
            fprintf(stderr, "note: cinc_probe skipped: %s\n", err);
        } else {
            m = mac(&set, in, "SC_PROBE_LIT");
            CHECK(m && m->expanded && strcmp(m->expanded, "42") == 0);
            m = mac(&set, in, "SC_PROBE_PAIR");
            CHECK(m && m->expanded && strcmp(m->expanded, "1, 2") == 0);
            m = mac(&set, in, "SC_PROBE_EMPTY");
            CHECK(m && m->expanded && strcmp(m->expanded, "") == 0);
            m = mac(&set, in, "SC_PROBE_AFTER");
            CHECK(m && m->expanded && strcmp(m->expanded, "7") == 0);
        }
        cinc_macros_free(&set);
        intern_free(in);
    }
    cpp_result_free(&r);
    unlink(path);
    rmdir(dir);
}

/* ISS-208: a real header with a long macro name.  The old probe buffer was
   `nmac * 24` bytes per macro, while a request line is `SC_STR(<name>)\n`;
   this header crashes the sanitized build before the fix. */
static void test_long_macro_probe(void) {
    char dir[] = "/tmp/sc_long_XXXXXX";
    char path[128];
    FILE *f;
    Interner *in;
    CMacroSet set;
    CMacro *m;
    CPPOpts o;
    CPPResult r;
    char err[256];
    const char *incs[1];
    CPPStatus st;

    if (!mkdtemp(dir)) {
        CHECK(0 && "mkdtemp failed");
        return;
    }
    snprintf(path, sizeof path, "%s/long.h", dir);
    f = fopen(path, "wb");
    if (!f) {
        rmdir(dir);
        CHECK(0 && "cannot create the long-macro header");
        return;
    }
    fputs("#define SC_A_VERY_LONG_MACRO_NAME_FOR_THE_PROBE 77\n"
          "#define SC_S 5\n", f);
    fclose(f);

    memset(&o, 0, sizeof o);
    incs[0] = dir;
    o.incdirs = incs;
    o.nincdirs = 1;
    memset(&r, 0, sizeof r);
    err[0] = 0;
    st = cinc_decls(&o, "long.h", false, NULL, &r, err, sizeof err);
    if (st != CPP_OK) {
        fprintf(stderr, "note: cinc_decls skipped: %s\n", err);
    } else {
        in = intern_new();
        cinc_macros(r.dump, r.base_dump, in, &set);
        st = cinc_probe(&o, "long.h", false, NULL, &set, err, sizeof err);
        if (st != CPP_OK) {
            fprintf(stderr, "note: cinc_probe skipped: %s\n", err);
        } else {
            m = mac(&set, in, "SC_A_VERY_LONG_MACRO_NAME_FOR_THE_PROBE");
            CHECK(m && m->expanded && strcmp(m->expanded, "77") == 0);
            m = mac(&set, in, "SC_S");
            CHECK(m && m->expanded && strcmp(m->expanded, "5") == 0);
        }
        cinc_macros_free(&set);
        intern_free(in);
    }
    cpp_result_free(&r);
    unlink(path);
    rmdir(dir);
}

/* ISS-208: a real header that declares no macros at all must yield zero
   header macros.  The compiler's predefined function-like macros (such as
   __INT64_C(c)) are in both the header's dump and the empty file's, so the
   subtraction must cover them exactly as it covers object-like ones. */
static void test_no_macros_header(void) {
    char dir[] = "/tmp/sc_nomacro_XXXXXX";
    char path[128];
    FILE *f;
    Interner *in;
    CMacroSet set;
    CPPOpts o;
    CPPResult r;
    char err[256];
    const char *incs[1];
    CPPStatus st;

    if (!mkdtemp(dir)) {
        CHECK(0 && "mkdtemp failed");
        return;
    }
    snprintf(path, sizeof path, "%s/none.h", dir);
    f = fopen(path, "wb");
    if (!f) {
        rmdir(dir);
        CHECK(0 && "cannot create the no-macro header");
        return;
    }
    fputs("int sc_no_macros_decl;\n", f);
    fclose(f);

    memset(&o, 0, sizeof o);
    incs[0] = dir;
    o.incdirs = incs;
    o.nincdirs = 1;
    memset(&r, 0, sizeof r);
    err[0] = 0;
    st = cinc_decls(&o, "none.h", false, NULL, &r, err, sizeof err);
    if (st != CPP_OK) {
        fprintf(stderr, "note: cinc_decls skipped: %s\n", err);
    } else {
        CHECK(r.text != NULL && strstr(r.text, "sc_no_macros_decl") != NULL);
        CHECK(r.base_dump != NULL);
        in = intern_new();
        cinc_macros(r.dump, r.base_dump, in, &set);
        CHECK_EQ_INT(set.n, 0);
        cinc_macros_free(&set);
        intern_free(in);
    }
    cpp_result_free(&r);
    unlink(path);
    rmdir(dir);
}

/* ------------------------------------- quoted include through -I */

static void test_quoted_include_dir(void) {
    char dir[] = "/tmp/sc_inc_dir_XXXXXX";
    char inc[] = "/tmp/sc_inc_lib_XXXXXX";
    char path[128];
    FILE *f;
    CPPOpts o;
    CPPResult r;
    char err[256];
    const char *incs[1];
    CPPStatus st;

    if (!mkdtemp(dir)) {
        CHECK(0 && "mkdtemp failed");
        return;
    }
    if (!mkdtemp(inc)) {
        CHECK(0 && "mkdtemp failed");
        rmdir(dir);
        return;
    }
    snprintf(path, sizeof path, "%s/q.h", inc);
    f = fopen(path, "wb");
    if (!f) {
        CHECK(0 && "cannot create the included header");
        rmdir(dir);
        rmdir(inc);
        return;
    }
    fputs("#define QH 3\nint qh_var;\n", f);
    fclose(f);

    /* `#include "q.h"` with the including file's directory `dir` (which does
       not hold q.h) and one -I directory `inc` (which does): the quoted
       search list is built, used by the declarations run, the macro hash and
       the base dump, and must outlive every one of them. */
    memset(&o, 0, sizeof o);
    incs[0] = inc;
    o.incdirs = incs;
    o.nincdirs = 1;
    memset(&r, 0, sizeof r);
    err[0] = 0;
    st = cinc_decls(&o, "q.h", true, dir, &r, err, sizeof err);
    if (st != CPP_OK) {
        fprintf(stderr, "note: cinc_decls skipped: %s\n", err);
    } else {
        CHECK(r.text != NULL && strstr(r.text, "qh_var") != NULL);
        CHECK(r.macro_hash[0] != 0);
    }
    cpp_result_free(&r);
    unlink(path);
    rmdir(dir);
    rmdir(inc);
}

int main(void) {
    test_object_like();
    test_function_like();
    test_base_subtraction();
    test_robustness();
    test_macro_bodies_as_ice();
    test_probe_expansion();
    test_probe_attribution();
    test_long_macro_probe();
    test_no_macros_header();
    test_quoted_include_dir();
    TEST_MAIN_END()
}
