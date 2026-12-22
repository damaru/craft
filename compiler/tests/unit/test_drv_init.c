#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "base/strbuf.h"
#include "driver/link.h"
#include "driver/paths.h"
#include "sema/fsutil.h"

/* The C text of sc_program_init: it includes only the headers of the linked
   bindings, calls sc_gc_init, sc_thread_init and sc_os_init in that order,
   casts unused parameters to void, and keeps the ABI object references
   through volatile lvalues.  Each generated file is compiled under
   -std=c99 -Wall -Wextra -Wpedantic -Werror against the runtime headers and
   run; the thread binding comes from libsc_thread_single.a and the test
   defines the OS and GC stubs itself. */

static char g_rt[4096];
static char g_archive[4096];
static char g_cc[512];

static void find_runtime(void) {
    const char *repo = getenv("CRAFT_REPO");
    char cand[4096];

    if (repo && *repo) {
        char *probe;

        snprintf(cand, sizeof cand, "%s/compiler/runtime", repo);
        probe = fs_join(cand, "include/craft_thread.h");
        if (fs_is_regular(probe)) {
            snprintf(g_rt, sizeof g_rt, "%s", cand);
            free(probe);
            return;
        }
        free(probe);
    }
    if (fs_is_regular("runtime/include/craft_thread.h")) {
        snprintf(g_rt, sizeof g_rt, "runtime");
        return;
    }
    {
        Paths p;

        if (paths_find(NULL, &p)) {
            char *rt = fs_dirname(p.rt_include);
            char *probe = rt ? fs_join(rt, "include/craft_thread.h") : NULL;

            if (rt && probe && fs_is_regular(probe))
                snprintf(g_rt, sizeof g_rt, "%s", rt);
            free(probe);
            free(rt);
            paths_free(&p);
        }
    }
}

static bool candidate_archive(const char *path) {
    if (path && fs_is_regular(path)) {
        snprintf(g_archive, sizeof g_archive, "%s", path);
        return true;
    }
    return false;
}

static void find_archive(int argc, char **argv) {
    char buf[4096];
    const char *rt = getenv("CRAFT_RT_LIB");
    const char *safe = getenv("CRAFT");

    if (rt && *rt) {
        snprintf(buf, sizeof buf, "%s/rt/libsc_thread_single.a", rt);
        if (candidate_archive(buf))
            return;
        snprintf(buf, sizeof buf, "%s/libsc_thread_single.a", rt);
        if (candidate_archive(buf))
            return;
    }
    if (safe && *safe) {
        char *dir = fs_dirname(safe);
        char *p = fs_join(dir, "rt/libsc_thread_single.a");

        if (candidate_archive(p)) {
            free(p);
            free(dir);
            return;
        }
        free(p);
        free(dir);
    }
    if (argc > 0 && argv && argv[0] && *argv[0] && strchr(argv[0], '/')) {
        char *exe = fs_realpath(argv[0]);

        if (exe) {
            char *unit = fs_dirname(exe);
            char *base = fs_dirname(unit);
            char *p = fs_join(base, "rt/libsc_thread_single.a");

            if (candidate_archive(p)) {
                free(p);
                free(base);
                free(unit);
                free(exe);
                return;
            }
            free(p);
            free(base);
            free(unit);
            free(exe);
        }
    }
#ifdef __linux__
    {
        char exe[4096];
        ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);

        if (n > 0) {
            char *unit, *base, *p;

            exe[n] = 0;
            unit = fs_dirname(exe);
            base = fs_dirname(unit);
            p = fs_join(base, "rt/libsc_thread_single.a");
            if (candidate_archive(p)) {
                free(p);
                free(base);
                free(unit);
                return;
            }
            free(p);
            free(base);
            free(unit);
        }
    }
#endif
    candidate_archive("build/rt/libsc_thread_single.a");
}

static void sb_quote(Sb *b, const char *s) {
    sb_putc(b, '\'');
    for (; *s; s++) {
        if (*s == '\'')
            sb_puts(b, "'\\''");
        else
            sb_putc(b, *s);
    }
    sb_putc(b, '\'');
}

static int run_cmd(const char *cmd) {
    int rc;

    fflush(NULL);
    rc = system(cmd);
    if (rc == -1)
        return -1;
    if (WIFEXITED(rc))
        return WEXITSTATUS(rc);
    if (WIFSIGNALED(rc))
        return 128 + WTERMSIG(rc);
    return rc;
}

static void has(const char *hay, const char *needle) {
    if (strstr(hay, needle) == NULL) {
        fprintf(stderr, "test_drv_init: missing \"%s\"\n--- source ---\n%s\n",
                needle, hay);
        sc_fails++;
    }
}

static void has_not(const char *hay, const char *needle) {
    if (strstr(hay, needle) != NULL) {
        fprintf(stderr, "test_drv_init: unexpected \"%s\"\n--- source ---\n%s\n",
                needle, hay);
        sc_fails++;
    }
}

static void before(const char *hay, const char *a, const char *b) {
    const char *pa = strstr(hay, a), *pb = strstr(hay, b);

    if (!pa || !pb || pa >= pb) {
        fprintf(stderr, "test_drv_init: \"%s\" must precede \"%s\"\n--- source ---\n%s\n",
                a, b, hay);
        sc_fails++;
    }
}

static void build_harness(Sb *out, const char *init, int expect_gc, int expect_os) {
    sb_puts(out, init);
    sb_puts(out,
            "\n#include <stdio.h>\n"
            "static int sc_gc_calls, sc_os_calls, sc_norder;\n"
            "static int sc_order[4];\n"
            "static int sc_test_os_argc;\n"
            "static char **sc_test_os_argv;\n"
            "void sc_program_init(int argc, char **argv);\n"
            "void sc_gc_init(void) { sc_gc_calls++; if (sc_norder < 4) sc_order[sc_norder++] = 1; }\n"
            "const int sc_os_abi_1 = 1;\n"
            "void sc_os_init(int argc, char **argv) { sc_os_calls++; if (sc_norder < 4) sc_order[sc_norder++] = 2; sc_test_os_argc = argc; sc_test_os_argv = argv; }\n"
            "int main(int argc, char **argv) {\n"
            "    sc_program_init(argc, argv);\n");
    sb_printf(out, "    if (sc_gc_calls != %d) return 11;\n", expect_gc);
    sb_printf(out, "    if (sc_os_calls != %d) return 12;\n", expect_os);
    sb_puts(out,
            "    if (sc_os_calls == 1) {\n"
            "        if (sc_test_os_argc != argc) return 13;\n"
            "        if (sc_test_os_argv != argv) return 14;\n"
            "    }\n"
            "    if (sc_gc_calls == 1 && sc_os_calls == 1) {\n"
            "        if (sc_norder != 2 || sc_order[0] != 1 || sc_order[1] != 2) return 15;\n"
            "    }\n"
            "    return 0;\n"
            "}\n");
}

static void compile_and_run(const char *tag, const LinkSet *set,
                            const char *init, int expect_gc, int expect_os,
                            const char *dir) {
    Sb src, cmd;
    char *spath = fs_join(dir, "init.c");
    char *cpath = fs_join(dir, "init.o");
    char *exe = fs_join(dir, "init.exe");
    int rc;

    sb_init(&src);
    build_harness(&src, init, expect_gc, expect_os);
    {
        FILE *f = fopen(spath, "wb");

        CHECK(f != NULL);
        if (!f) {
            sb_free(&src);
            free(spath);
            free(cpath);
            free(exe);
            return;
        }
        fputs(sb_str(&src), f);
        fclose(f);
    }

    sb_init(&cmd);
    sb_quote(&cmd, g_cc);
    sb_puts(&cmd, " -std=c99 -Wall -Wextra -Wpedantic -Werror ");
    {
        Sb inc;
        static const char *const subdirs[] = { "include", "thread/single", "os/posix" };
        size_t i;

        for (i = 0; i < sizeof subdirs / sizeof subdirs[0]; i++) {
            sb_init(&inc);
            sb_printf(&inc, "-I%s/%s", g_rt, subdirs[i]);
            sb_quote(&cmd, sb_str(&inc));
            sb_putc(&cmd, ' ');
            sb_free(&inc);
        }
    }
    sb_quote(&cmd, spath);
    sb_putc(&cmd, ' ');
    sb_quote(&cmd, g_archive);
    sb_puts(&cmd, " -o ");
    sb_quote(&cmd, exe);
    rc = run_cmd(sb_str(&cmd));
    if (rc != 0) {
        fprintf(stderr, "test_drv_init: compile failed for %s (status %d)\n",
                tag, rc);
        sc_fails++;
    } else {
        Sb run;

        sb_init(&run);
        sb_quote(&run, exe);
        sb_puts(&run, " alpha beta");
        rc = run_cmd(sb_str(&run));
        if (rc != 0) {
            fprintf(stderr, "test_drv_init: run failed for %s (status %d)\n",
                    tag, rc);
            sc_fails++;
        }
        sb_free(&run);
    }

    sb_free(&cmd);
    sb_free(&src);
    remove(spath);
    remove(exe);
    remove(cpath);
    free(spath);
    free(cpath);
    free(exe);
    (void)set;
}

int main(int argc, char **argv) {
    char tmpl[] = "/tmp/craft-init-XXXXXX";
    const char *cc = getenv("CC");
    char *init;
    LinkSet set;

    snprintf(g_cc, sizeof g_cc, "%s", (cc && *cc) ? cc : "cc");
    find_runtime();
    find_archive(argc, argv);
    CHECK(g_rt[0] != '\0');
    CHECK(g_archive[0] != '\0');
    if (!g_rt[0] || !g_archive[0]) {
        if (!g_archive[0])
            fprintf(stderr, "test_drv_init: libsc_thread_single.a not found\n");
        TEST_MAIN_END()
    }
    CHECK(mkdtemp(tmpl) != NULL);
    if (tmpl[0] == '\0')
        TEST_MAIN_END();

    /* Empty set: no headers, no calls, unused parameters cast to void. */
    memset(&set, 0, sizeof set);
    init = link_init_source(&set);
    has(init, "void sc_program_init(int argc, char **argv)");
    has(init, "(void)argc;");
    has(init, "(void)argv;");
    has_not(init, "#include");
    has_not(init, "sc_gc_init(");
    has_not(init, "sc_thread_init(");
    has_not(init, "sc_os_init(");
    compile_and_run("empty", &set, init, 0, 0, tmpl);
    free(init);

    /* Thread binding only: its header, its ABI object, its initialiser, and
       unused argc/argv cast to void. */
    memset(&set, 0, sizeof set);
    set.thread = true;
    set.thread_name = "single";
    init = link_init_source(&set);
    has(init, "#include \"craft_thread.h\"");
    has_not(init, "craft_gc.h");
    has_not(init, "craft_os.h");
    has_not(init, "craft_math.h");
    has(init, "sc_thread_abi_1");
    has(init, "sc_thread_init();");
    has_not(init, "sc_os_abi_1");
    has_not(init, "sc_os_init(");
    has(init, "(void)argc;");
    has(init, "(void)argv;");
    compile_and_run("thread", &set, init, 0, 0, tmpl);
    free(init);

    /* All three initialisers in fixed order GC -> thread -> OS. */
    memset(&set, 0, sizeof set);
    set.gc = true;
    set.thread = true;
    set.thread_name = "single";
    set.os = true;
    set.os_name = "posix";
    init = link_init_source(&set);
    has(init, "#include \"craft_gc.h\"");
    has(init, "#include \"craft_thread.h\"");
    has(init, "#include \"craft_os.h\"");
    has_not(init, "craft_math.h");
    before(init, "craft_gc.h", "craft_thread.h");
    before(init, "craft_thread.h", "craft_os.h");
    has(init, "sc_gc_init();");
    has(init, "sc_thread_init();");
    has(init, "sc_os_init(argc, argv);");
    before(init, "sc_gc_init();", "sc_thread_init();");
    before(init, "sc_thread_init();", "sc_os_init(argc, argv);");
    has(init, "sc_thread_abi_1");
    has(init, "sc_os_abi_1");
    has_not(init, "(void)argc;");
    has_not(init, "(void)argv;");
    compile_and_run("all", &set, init, 1, 1, tmpl);
    free(init);

    /* Thread and OS without GC: the GC header and call are absent. */
    memset(&set, 0, sizeof set);
    set.thread = true;
    set.thread_name = "single";
    set.os = true;
    set.os_name = "posix";
    init = link_init_source(&set);
    has(init, "craft_thread.h");
    has(init, "craft_os.h");
    has_not(init, "craft_gc.h");
    has_not(init, "sc_gc_init(");
    before(init, "sc_thread_init();", "sc_os_init(argc, argv);");
    compile_and_run("thread_os", &set, init, 0, 1, tmpl);
    free(init);

    /* GC and thread without OS: unused parameter casts remain and there is
       no OS header or ABI reference. */
    memset(&set, 0, sizeof set);
    set.gc = true;
    set.thread = true;
    set.thread_name = "single";
    init = link_init_source(&set);
    has(init, "craft_gc.h");
    has(init, "craft_thread.h");
    has_not(init, "craft_os.h");
    has_not(init, "sc_os_abi_1");
    has(init, "(void)argc;");
    has(init, "(void)argv;");
    before(init, "sc_gc_init();", "sc_thread_init();");
    compile_and_run("gc_thread", &set, init, 1, 0, tmpl);
    free(init);

    /* Math is a linked binding header with no init call. */
    memset(&set, 0, sizeof set);
    set.math = true;
    init = link_init_source(&set);
    has(init, "#include \"craft_math.h\"");
    has_not(init, "sc_gc_init(");
    has_not(init, "sc_thread_init(");
    has_not(init, "sc_os_init(");
    has(init, "(void)argc;");
    compile_and_run("math", &set, init, 0, 0, tmpl);
    free(init);

    rmdir(tmpl);
    TEST_MAIN_END()
}
