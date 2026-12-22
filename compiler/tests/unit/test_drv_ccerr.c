#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/ccerr.h"
#include "driver/ldmsg.h"
#include "lower/cwriter.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static SrcMap *test_map(void) {
    SrcMap *m = srcmap_new();

    srcmap_add(m, "test.craft", "", 0);
    return m;
}

static char *render(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

static char *xdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

/* ---- C compiler error mapping ---- */

static const char *const gcc_width =
    "unit.c:12:1: error: size of array 'sc_layout_chk_0' is negative\n"
    "   12 | typedef char sc_layout_chk_0[(sizeof(void *) == 4) ? 1 : -1];\n"
    "      | ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n";
static const char *const clang_width =
    "unit.c:12:14: error: 'sc_layout_chk_0' declared as an array with a negative size\n"
    "typedef char sc_layout_chk_0[(sizeof(void *) == 4) ? 1 : -1];\n"
    "             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n";
static const char *const gcc_size =
    "unit.c:13:1: error: size of array 'sc_layout_chk_1' is negative\n";
static const char *const clang_size =
    "unit.c:13:14: error: 'sc_layout_chk_1' declared as an array with a negative size\n";
static const char *const gcc_align =
    "unit.c:14:1: error: size of array 'sc_layout_chk_2' is negative\n";
static const char *const clang_align =
    "unit.c:14:14: error: 'sc_layout_chk_2' declared as an array with a negative size\n";
static const char *const gcc_offset =
    "unit.c:15:1: error: size of array 'sc_layout_chk_3' is negative\n";
static const char *const clang_offset =
    "unit.c:15:14: error: 'sc_layout_chk_3' declared as an array with a negative size\n";
static const char *const gcc_other =
    "unit.c:1:1: error: expected ';' before '}' token\n";
static const char *const clang_other =
    "unit.c:1:1: error: expected ';' after expression\n";

static void ccerr_classify_checks(void) {
    LayoutChk ch[4];
    unsigned id;

    memset(ch, 0, sizeof ch);
    ch[0].id = 0; ch[0].kind = LC_WIDTH;
    ch[1].id = 1; ch[1].kind = LC_SIZE;
    ch[2].id = 2; ch[2].kind = LC_ALIGN;
    ch[3].id = 3; ch[3].kind = LC_OFFSET;

    /* Canned GCC and Clang texts for each check kind. */
    id = 0;
    CHECK_EQ_INT(ccerr_classify(gcc_width, ch, 4, &id), E_405);
    CHECK_EQ_INT(id, 0);
    id = 0;
    CHECK_EQ_INT(ccerr_classify(clang_width, ch, 4, &id), E_405);
    CHECK_EQ_INT(id, 0);

    id = 99;
    CHECK_EQ_INT(ccerr_classify(gcc_size, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 1);
    id = 99;
    CHECK_EQ_INT(ccerr_classify(clang_size, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 1);

    id = 99;
    CHECK_EQ_INT(ccerr_classify(gcc_align, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 2);
    id = 99;
    CHECK_EQ_INT(ccerr_classify(clang_align, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 2);

    id = 99;
    CHECK_EQ_INT(ccerr_classify(gcc_offset, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 3);
    id = 99;
    CHECK_EQ_INT(ccerr_classify(clang_offset, ch, 4, &id), E_408);
    CHECK_EQ_INT(id, 3);

    /* Other C diagnostics are E405 with no check id. */
    id = 0;
    CHECK_EQ_INT(ccerr_classify(gcc_other, ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 0;
    CHECK_EQ_INT(ccerr_classify(clang_other, ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);

    /* A named check outside the table, a suffix, a prefix and emptiness. */
    id = 0;
    CHECK_EQ_INT(ccerr_classify(
        "error: 'sc_layout_chk_9' declared as an array with a negative size\n",
        ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 0;
    CHECK_EQ_INT(ccerr_classify(
        "error: 'sc_layout_chk_0x' declared with a negative size\n",
        ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 0;
    CHECK_EQ_INT(ccerr_classify(
        "error: 'xsc_layout_chk_0' declared with a negative size\n",
        ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 7;
    CHECK_EQ_INT(ccerr_classify("", ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 7;
    CHECK_EQ_INT(ccerr_classify(NULL, ch, 4, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    id = 7;
    CHECK_EQ_INT(ccerr_classify("sc_layout_chk_0", NULL, 0, &id), E_405);
    CHECK_EQ_INT(id, UINT32_MAX);
    /* check_id may be NULL */
    CHECK_EQ_INT(ccerr_classify(gcc_width, ch, 4, NULL), E_405);
    CHECK_EQ_INT(ccerr_classify(gcc_size, ch, 4, NULL), E_408);
}

static void ccerr_report_checks(void) {
    LayoutChk ch[4];
    SrcMap *m = test_map();
    Diags *d;
    char *s;

    memset(ch, 0, sizeof ch);
    ch[0].id = 0; ch[0].kind = LC_WIDTH; ch[0].expect = 4;
    ch[0].what = xdup("i32 width");
    ch[0].c_expr = xdup("sizeof(i32)");
    ch[1].id = 1; ch[1].kind = LC_SIZE; ch[1].expect = 16;
    ch[1].what = xdup("struct S size");
    ch[1].c_expr = xdup("sizeof(struct S)");
    ch[2].id = 2; ch[2].kind = LC_ALIGN; ch[2].expect = 8;
    ch[2].what = xdup("struct S align");
    ch[2].c_expr = xdup("_Alignof(struct S)");
    ch[3].id = 3; ch[3].kind = LC_OFFSET; ch[3].expect = 24;
    ch[3].what = xdup("S.field offset");
    ch[3].c_expr = xdup("offsetof(struct S, field)");

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, gcc_width, "linux-x86_64", ch, 4,
                              "gen/unit.c"), 405);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    s = render(d);
    CHECK(strstr(s, "E405") != NULL);
    CHECK(strstr(s, "width layout check 0") != NULL);
    CHECK(strstr(s, "i32 width") != NULL);
    CHECK(strstr(s, "linux-x86_64") != NULL);
    CHECK(strstr(s, "expected 4") != NULL);
    CHECK(strstr(s, "sizeof(i32)") != NULL);
    CHECK(strstr(s, "sc_layout_chk_0") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, gcc_size, "linux-x86_64", ch, 4,
                              "gen/unit.c"), 408);
    s = render(d);
    CHECK(strstr(s, "E408") != NULL);
    CHECK(strstr(s, "size layout check 1") != NULL);
    CHECK(strstr(s, "struct S size") != NULL);
    CHECK(strstr(s, "expected 16") != NULL);
    CHECK(strstr(s, "sizeof(struct S)") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, clang_align, "linux-aarch64", ch, 4,
                              "unit.c"), 408);
    s = render(d);
    CHECK(strstr(s, "E408") != NULL);
    CHECK(strstr(s, "align layout check 2") != NULL);
    CHECK(strstr(s, "linux-aarch64") != NULL);
    CHECK(strstr(s, "expected 8") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, clang_offset, NULL, ch, 4, "unit.c"), 408);
    s = render(d);
    CHECK(strstr(s, "E408") != NULL);
    CHECK(strstr(s, "offset layout check 3") != NULL);
    CHECK(strstr(s, "unknown target") != NULL);
    CHECK(strstr(s, "expected 24") != NULL);
    CHECK(strstr(s, "offsetof(struct S, field)") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, gcc_other, "linux-x86_64", ch, 4,
                              "gen/unit.c"), 405);
    s = render(d);
    CHECK(strstr(s, "E405") != NULL);
    CHECK(strstr(s, "gen/unit.c") != NULL);
    CHECK(strstr(s, "expected ';'") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, "error: boom\n", "t", ch, 4, NULL), 405);
    s = render(d);
    CHECK(strstr(s, "C compiler rejected generated C") != NULL);
    CHECK(strstr(s, "error: boom") != NULL);
    free(s);
    diags_free(d);

    /* No diagnostics object: no code and no crash. */
    CHECK_EQ_INT(ccerr_report(NULL, gcc_width, "t", ch, 4, "u.c"), 0);
    d = diags_new(m);
    CHECK_EQ_INT(ccerr_report(d, NULL, NULL, ch, 4, NULL), 405);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    diags_free(d);

    for (int i = 0; i < 4; i++) {
        free((char *)ch[i].what);
        free((char *)ch[i].c_expr);
    }
    srcmap_free(m);
}

/* A real compiler rejection of a generated layout check is classified from
   its actual text. */
static void ccerr_real_compile(void) {
    char dir[] = "/tmp/craft-ccerr-XXXXXX";
    char cpath[512], opath[512];
    const char *cc = getenv("CC");
    LayoutChk ch[2];
    SrcMap *m;
    Diags *d;

    if (!cc || !*cc)
        cc = "cc";
    CHECK(mkdtemp(dir) != NULL);
    snprintf(cpath, sizeof cpath, "%s/unit.c", dir);
    snprintf(opath, sizeof opath, "%s/unit.o", dir);

    memset(ch, 0, sizeof ch);
    ch[0].id = 0; ch[0].kind = LC_WIDTH; ch[0].expect = 4;
    ch[0].what = "pointer width";
    ch[0].c_expr = "(sizeof(void *) == 4)";
    ch[1].id = 1; ch[1].kind = LC_SIZE; ch[1].expect = 16;
    ch[1].what = "int size";
    ch[1].c_expr = "sizeof(int)";

    /* First check is a width claim, so a bad width is E405. */
    {
        FILE *f = fopen(cpath, "w");
        char *argv[] = {
            (char *)cc, (char *)"-std=c99", (char *)"-c",
            cpath, (char *)"-o", opath, NULL
        };
        CcRun r;
        unsigned id = 99;
        int code;
        char *s;

        CHECK(f != NULL);
        if (f) {
            fputs("typedef char sc_layout_chk_0[(sizeof(void *) == 4) ? 1 : -1];\n", f);
            fclose(f);
        }
        memset(&r, 0, sizeof r);
        CHECK(cc_run(argv, &r) != 0);
        CHECK(r.err != NULL && strstr(r.err, "sc_layout_chk_0") != NULL);
        CHECK_EQ_INT(ccerr_classify(r.err && *r.err ? r.err : r.out,
                                    ch, 2, &id), E_405);
        CHECK_EQ_INT(id, 0);
        m = test_map();
        d = diags_new(m);
        code = ccerr_report(d, r.err && *r.err ? r.err : r.out,
                            "linux-x86_64", ch, 2, cpath);
        CHECK_EQ_INT(code, 405);
        s = render(d);
        CHECK(strstr(s, "width layout check 0") != NULL);
        CHECK(strstr(s, "linux-x86_64") != NULL);
        CHECK(strstr(s, "pointer width") != NULL);
        free(s);
        diags_free(d);
        srcmap_free(m);
        free(r.out);
        free(r.err);
    }

    /* Second check is a layout-model size claim, so a bad size is E408. */
    {
        FILE *f = fopen(cpath, "w");
        char *argv[] = {
            (char *)cc, (char *)"-std=c99", (char *)"-c",
            cpath, (char *)"-o", opath, NULL
        };
        CcRun r;
        unsigned id = 99;
        int code;
        char *s;

        CHECK(f != NULL);
        if (f) {
            fputs("typedef char sc_layout_chk_1[(sizeof(int) == 16) ? 1 : -1];\n", f);
            fclose(f);
        }
        memset(&r, 0, sizeof r);
        CHECK(cc_run(argv, &r) != 0);
        CHECK(r.err != NULL && strstr(r.err, "sc_layout_chk_1") != NULL);
        CHECK_EQ_INT(ccerr_classify(r.err && *r.err ? r.err : r.out,
                                    ch, 2, &id), E_408);
        CHECK_EQ_INT(id, 1);
        m = test_map();
        d = diags_new(m);
        code = ccerr_report(d, r.err && *r.err ? r.err : r.out,
                            "arm32-none", ch, 2, cpath);
        CHECK_EQ_INT(code, 408);
        s = render(d);
        CHECK(strstr(s, "size layout check 1") != NULL);
        CHECK(strstr(s, "int size") != NULL);
        CHECK(strstr(s, "arm32-none") != NULL);
        free(s);
        diags_free(d);
        srcmap_free(m);
        free(r.out);
        free(r.err);
    }

    remove(cpath);
    remove(opath);
    rmdir(dir);
}

/* ---- linker message mapping ---- */

typedef struct LdCase {
    const char *text;
    LdMsgKind kind;
    const char *symbol;      /* NULL when no symbol is expected */
} LdCase;

static const LdCase ld_cases[] = {
    {
        "/usr/bin/ld: /tmp/a.o: in function `main':\n"
        "a.c:(.text+0x12): multiple definition of `foo';\n"
        "/tmp/b.o:b.c:(.text+0x0): first defined here\n"
        "collect2: error: ld returned 1 exit status\n",
        LDMSG_DUPLICATE, "foo"
    },
    {
        "duplicate symbol _foo in:\n"
        "    /tmp/a.o\n"
        "    /tmp/b.o\n"
        "ld: 1 duplicate symbol for architecture x86_64\n"
        "clang: error: linker command failed with exit code 1\n",
        LDMSG_DUPLICATE, "_foo"
    },
    {
        "ld.lld: error: duplicate symbol: foo\n"
        ">>> defined at a.c:1\n"
        ">>> defined at b.c:1\n",
        LDMSG_DUPLICATE, "foo"
    },
    {
        "/usr/bin/ld: /tmp/main.o: in function `main':\n"
        "main.c:(.text+0x20): undefined reference to `sc_platform_trap'\n"
        "collect2: error: ld returned 1 exit status\n",
        LDMSG_PLATFORM_HOOK, "sc_platform_trap"
    },
    {
        "ld.lld: error: undefined symbol: sc_platform_abort\n"
        ">>> referenced by main.o:(main)\n",
        LDMSG_PLATFORM_HOOK, "sc_platform_abort"
    },
    {
        "ld.lld: error: undefined symbol: sc_platform_entropy\n",
        LDMSG_PLATFORM_HOOK, "sc_platform_entropy"
    },
    {
        "/usr/bin/ld: /tmp/main.o: in function `main':\n"
        "main.c:(.text+0x30): undefined reference to `sc_thread_abi_1'\n",
        LDMSG_ABI, "sc_thread_abi_1"
    },
    {
        "Undefined symbols for architecture arm64:\n"
        "  \"_sc_os_abi_1\", referenced from:\n"
        "      _main in main.o\n"
        "ld: symbol(s) not found for architecture arm64\n"
        "clang: error: linker command failed with exit code 1\n",
        LDMSG_ABI, "sc_os_abi_1"
    },
    {
        "ld.lld: error: undefined symbol: sc_thread_abi_1\n",
        LDMSG_ABI, "sc_thread_abi_1"
    },
    {
        "/usr/bin/ld: /tmp/main.o: in function `main':\n"
        "main.c:(.text+0x40): undefined reference to `missing_fn'\n",
        LDMSG_UNRESOLVED, "missing_fn"
    },
    {
        "ld.lld: error: undefined symbol: missing_fn\n"
        ">>> referenced by main.o:(main)\n",
        LDMSG_UNRESOLVED, "missing_fn"
    },
    {
        "Undefined symbols for architecture x86_64:\n"
        "  \"_bar\", referenced from:\n"
        "      _main in main.o\n"
        "ld: symbol(s) not found for architecture x86_64\n"
        "clang: error: linker command failed with exit code 1\n",
        LDMSG_UNRESOLVED, "_bar"
    },
    {
        "clang: error: linker command failed with exit code 1\n",
        LDMSG_OTHER, NULL
    },
    {
        "collect2: error: ld returned 1 exit status\n",
        LDMSG_OTHER, NULL
    },
};

static void ldmsg_classify_checks(void) {
    size_t i;

    for (i = 0; i < sizeof ld_cases / sizeof ld_cases[0]; i++) {
        char *sym = NULL;
        LdMsgKind k = ldmsg_classify(ld_cases[i].text, &sym);

        CHECK_EQ_INT(k, ld_cases[i].kind);
        if (ld_cases[i].symbol) {
            CHECK(sym != NULL);
            if (sym)
                CHECK_EQ_STR(sym, ld_cases[i].symbol);
        } else {
            CHECK(sym == NULL);
        }
        free(sym);
    }
    CHECK_EQ_INT(ldmsg_classify(NULL, NULL), LDMSG_OTHER);
    CHECK_EQ_INT(ldmsg_classify("", NULL), LDMSG_OTHER);
    CHECK_EQ_INT(ldmsg_classify("not a linker message", NULL), LDMSG_OTHER);
}

static void ldmsg_report_checks(void) {
    SrcMap *m = test_map();
    Diags *d;
    char *s;

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[3].text, "linux-x86_64"), 406);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "missing platform hook 'sc_platform_trap'") != NULL);
    CHECK(strstr(s, "linux-x86_64") != NULL);
    CHECK(strstr(s, "undefined reference") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[6].text, "linux-x86_64"), 406);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "binding ABI marker 'sc_thread_abi_1'") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[0].text, "linux-x86_64"), 406);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "duplicate external symbol 'foo'") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[7].text, "linux-aarch64"), 406);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "binding ABI marker 'sc_os_abi_1'") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[9].text, "linux-x86_64"), 406);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "unresolved symbol 'missing_fn'") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, ld_cases[12].text, NULL), 406);
    s = render(d);
    CHECK(strstr(s, "E406") != NULL);
    CHECK(strstr(s, "link failed on target target") != NULL);
    CHECK(strstr(s, "linker command failed") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK_EQ_INT(ldmsg_report(d, "", "t"), 406);
    s = render(d);
    CHECK(strstr(s, "link failed on target t: linker failed") != NULL);
    free(s);
    diags_free(d);

    CHECK_EQ_INT(ldmsg_report(NULL, "undefined reference to `x'", "t"), 0);
    srcmap_free(m);
}

int main(void) {
    ccerr_classify_checks();
    ccerr_report_checks();
    ccerr_real_compile();
    ldmsg_classify_checks();
    ldmsg_report_checks();
    TEST_MAIN_END()
}
