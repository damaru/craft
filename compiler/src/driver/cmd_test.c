#include "cmd_sema.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "driver/ccdrv.h"
#include "driver/build.h"
#include "driver/paths.h"
#include "driver/unit_pipe.h"
#include "sema/fsutil.h"

int cmd_test_build_objects(Session *s, const char *out_dir,
                           char ***paths_out, size_t *n_out);

typedef struct TestEnt {
    char *cname;
    char *name;
    char *file;
    uint32_t line;
} TestEnt;

/* dyn `craft test` CLI driver (spec/lib/test.md §6.4-§6.5).
 * Compiles the unit in --test-mode, generates a TAP 13 harness using
 * runtime/include/craft_testrun.h (libsc_testrun.a), links it against the
 * core runtime archives, and runs the test binary. */

static const char *test_cc(const Options *o) {
    const char *cc = (o && o->cc && *o->cc) ? o->cc : NULL;

    if (!cc)
        cc = getenv("CRAFT_CC");
    if (!cc || !*cc)
        cc = getenv("CC");
    return (cc && *cc) ? cc : "cc";
}

static char *dup_s(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static int run_test_bin(const char *prog) {
    pid_t pid = fork();
    int st;

    if (pid < 0)
        return 127;
    if (pid == 0) {
        char *argv[2];

        argv[0] = (char *)prog;
        argv[1] = NULL;
        execv(prog, argv);
        _exit(127);
    }
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return 127;
    if (WIFEXITED(st))
        return WEXITSTATUS(st);
    if (WIFSIGNALED(st))
        return 128 + WTERMSIG(st);
    return 127;
}

static void write_c_escaped(FILE *f, const char *s) {
    fputc('"', f);
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\')
            fputc('\\', f);
        fputc(*s, f);
    }
    fputc('"', f);
}

int cmd_test(Session *s) {
    const Options *o = s ? s->opt : NULL;
    Options topt;
    Session ts;
    Paths paths;
    UnitOut uout;
    char dirbuf[128];
    const char *out_dir;
    char *harness_c = NULL, *bin_path = NULL;
    char *inc_rt = NULL;
    TestEnt *tests = NULL;
    size_t ntests = 0, i;
    FILE *hf;
    char *argv[512];
    size_t ac = 0;
    CcRun r;
    int rc;

    if (!o || !o->nfiles) {
        fputs("craft: error: test: no input file\n", stderr);
        return 2;
    }
    if (!paths_find(o->argv0, &paths)) {
        fputs("craft: error: test: cannot locate the toolchain root\n", stderr);
        return 2;
    }

    if (o->out_dir && *o->out_dir) {
        out_dir = o->out_dir;
    } else {
        snprintf(dirbuf, sizeof dirbuf, "/tmp/craft_test_%u", (unsigned)getpid());
        out_dir = dirbuf;
    }
    if (fs_mkdirs(out_dir) != 0) {
        fprintf(stderr, "craft: error: test: cannot create %s\n", out_dir);
        paths_free(&paths);
        return 2;
    }

    topt = *o;
    topt.test_mode = true;
    topt.out_dir = out_dir;
    topt.emit_c = true;
    ts = *s;
    ts.opt = &topt;

    memset(&uout, 0, sizeof uout);
    rc = unit_compile_with(&ts, 0, "sc_test_unit", false, &uout);
    if (rc != 0 || !uout.c_path) {
        paths_free(&paths);
        return rc != 0 ? rc : 1;
    }

    if (uout.nexports > 0 && uout.exports) {
        tests = xcalloc(uout.nexports, sizeof *tests);
        for (i = 0; i < uout.nexports; i++) {
            const CExport *ex = &uout.exports[i];
            const char *nm = ex->name;

            if (!nm || !*nm || !ex->is_test)
                continue;
            tests[ntests].cname = dup_s(nm);
            tests[ntests].name = dup_s(ex->src_name ? ex->src_name : nm);
            tests[ntests].file = dup_s(ex->file ? ex->file : "");
            tests[ntests].line = ex->line;
            ntests++;
        }
    }

    harness_c = fs_join(out_dir, "sc_test_main.c");
    bin_path = fs_join(out_dir, "sc_test_runner");
    hf = fopen(harness_c, "wb");
    if (!hf) {
        fprintf(stderr, "craft: error: test: cannot write %s\n", harness_c);
        free(tests);
        free(harness_c);
        free(bin_path);
        paths_free(&paths);
        return 2;
    }
    fputs("#include \"craft_testrun.h\"\n", hf);
    fputs("void sc_program_init(int argc, char **argv) { (void)argc; (void)argv; }\n", hf);
    for (i = 0; i < ntests; i++)
        fprintf(hf, "extern void %s(void);\n", tests[i].cname);
    fputs("int main(void) {\n", hf);
    if (ntests == 0) {
        fputs("    static const sc_test_case cases[1] = {{0, 0, 0, 0}};\n", hf);
    } else {
        fputs("    static const sc_test_case cases[] = {\n", hf);
        for (i = 0; i < ntests; i++) {
            fputs("        { ", hf);
            write_c_escaped(hf, tests[i].name);
            fputs(", ", hf);
            write_c_escaped(hf, tests[i].file);
            fprintf(hf, ", %uu, %s },\n", (unsigned)tests[i].line, tests[i].cname);
        }
        fputs("    };\n", hf);
    }
    fputs("    sc_test_opts opts;\n", hf);
    fputs("    opts.filter = ", hf);
    if (o->test_filter && *o->test_filter)
        write_c_escaped(hf, o->test_filter);
    else
        fputs("0", hf);
    fputs(";\n", hf);
    fprintf(hf, "    opts.list_only = %d;\n", o->test_list ? 1 : 0);
    fprintf(hf, "    opts.no_isolate = %d;\n", o->test_no_isolate ? 1 : 0);
    fprintf(hf, "    opts.timeout_ms = %lluULL;\n", (unsigned long long)o->test_timeout_ms);
    fprintf(hf, "    opts.seed = %lluULL;\n",
            (unsigned long long)(o->test_seed_set ? o->test_seed : UINT64_C(0x5AFEC0DE5AFEC0DE)));
    fprintf(hf, "    return sc_test_run_all(cases, %zu, &opts);\n", ntests);
    fputs("}\n", hf);
    fclose(hf);

    /* Compile the test unit and every imported unit in test mode to
       objects, then link them with the generated TAP harness. */
    {
        char **objs = NULL;
        size_t nobjs = 0, oi;
        char *hobj = fs_join(out_dir, "sc_test_main.o");
        char **hargv = xcalloc(16, sizeof *hargv);
        size_t hac = 0;

        hargv[hac++] = dup_s(test_cc(o));
        hargv[hac++] = dup_s("-std=c99");
        if (paths.rt_include) {
            inc_rt = xmalloc(strlen(paths.rt_include) + 3);
            sprintf(inc_rt, "-I%s", paths.rt_include);
            hargv[hac++] = inc_rt;
            inc_rt = NULL;
        }
        hargv[hac++] = dup_s("-c");
        hargv[hac++] = dup_s(harness_c);
        hargv[hac++] = dup_s("-o");
        hargv[hac++] = dup_s(hobj);
        hargv[hac] = NULL;
        memset(&r, 0, sizeof r);
        if (cc_run(hargv, &r) != 0) {
            if (r.err && r.nerr) fputs(r.err, stderr);
            free(r.out); free(r.err);
            for (i = 0; i < hac; i++) free(hargv[i]);
            free(hargv);
            free(hobj);
            rc = 2;
            goto done;
        }
        free(r.out); free(r.err);
        for (i = 0; i < hac; i++) free(hargv[i]);
        free(hargv);

        rc = cmd_test_build_objects(s, out_dir, &objs, &nobjs);
        if (rc != 0) {
            free(hobj);
            goto done;
        }
        argv[ac++] = dup_s(test_cc(o));
        argv[ac++] = dup_s("-std=c99");
        argv[ac++] = dup_s(hobj);
        for (oi = 0; oi < nobjs; oi++)
            argv[ac++] = dup_s(objs[oi]);
        {
            static const char *const libs[] = {
                "libsc_thread_single.a", "libsc_json.a", "libsc_dyn.a",
                "libsc_gc_boehm.a", "libsc_os_posix.a", "libsc_thread_single.a",
                "libsc_num.a", "libsc_math_core.a", "libsc_math_exact.a",
                "libsc_math_system.a", "libsc_testrun.a", "libsc_trap.a",
                "libsc_platform.a", "libsc_mem.a"
            };
            for (i = 0; i < sizeof libs / sizeof libs[0]; i++) {
                char *lp = paths.rt_lib ? fs_join(paths.rt_lib, libs[i]) : NULL;
                if (lp && fs_is_regular(lp))
                    argv[ac++] = lp;
                else
                    free(lp);
            }
        }
        argv[ac++] = dup_s("-lm");
        argv[ac++] = dup_s("-lgc");
        argv[ac++] = dup_s("-lpthread");
        argv[ac++] = dup_s("-o");
        argv[ac++] = dup_s(bin_path);
        argv[ac] = NULL;
        for (oi = 0; oi < nobjs; oi++) free(objs[oi]);
        free(objs);
        free(hobj);
    }

    memset(&r, 0, sizeof r);
    rc = cc_run(argv, &r);
    if (rc != 0) {
        if (r.err && r.nerr)
            fputs(r.err, stderr);
        rc = 2;
    } else {
        rc = run_test_bin(bin_path);
    }

    free(r.out);
    free(r.err);
    for (i = 0; i < ac; i++)
        free(argv[i]);
done:
    unit_out_free(&uout);
    if (tests) {
        for (i = 0; i < ntests; i++) {
            free(tests[i].cname);
            free(tests[i].name);
            free(tests[i].file);
        }
    }
    free(tests);
    free(harness_c);
    free(bin_path);
    paths_free(&paths);
    return rc;
}
