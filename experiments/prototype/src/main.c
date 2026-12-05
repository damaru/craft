#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "check.h"
#include "ct.h"
#include "lower.h"
#include "obcheck.h"
#include "parser.h"

#define MAX_INC 32

static void usage(void)
{
    fprintf(stderr, "usage: safec [-I DIR]... [--fuel N] [--stats] [--check | --dump | --parse-only] FILE.sc\n"
                    "       safec [-I DIR]... [--fuel N] [--stats] --emit-c FILE.sc OUT.c\n"
                    "       safec --check-obligations FILE.sc\n"
                    "  --skip-borrow: test harness only (E3); skips the borrow obligations, so a program\n"
                    "                 accepted with it is not checked for ownership or borrows\n");
}

static int write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    int ok;

    if (!f)
        return -1;
    ok = fputs(text, f) >= 0;
    ok = fclose(f) == 0 && ok;
    return ok ? 0 : -1;
}

int main(int argc, char **argv)
{
    char *src;
    size_t len;
    Arena ar = {NULL};
    Diag d = {0, 0, ""};
    Node *prog;
    const char *file = NULL;
    const char *out = NULL;
    const char *incdirs[MAX_INC];
    int nincdirs = 0;
    unsigned long long fuel = 1000000ULL;
    unsigned long long steps = 0;
    int stats = 0;
    int emit = 0;
    int dump = 0;
    int parse_only = 0;
    int oblig = 0;
    int skip_borrow = 0;
    int rc = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--check") == 0)
            dump = 0;
        else if (strcmp(argv[i], "--parse-only") == 0)
            parse_only = 1;
        else if (strcmp(argv[i], "--skip-borrow") == 0)
            skip_borrow = 1; /* lowering-only tests; never used for a real build */
        else if (strcmp(argv[i], "--check-obligations") == 0)
            oblig = 1;
        else if (strcmp(argv[i], "--dump") == 0)
            dump = 1;
        else if (strcmp(argv[i], "--stats") == 0)
            stats = 1;
        else if (strcmp(argv[i], "--fuel") == 0 && i + 1 < argc)
            fuel = strtoull(argv[++i], NULL, 10);
        else if (strncmp(argv[i], "-I", 2) == 0 && nincdirs < MAX_INC) {
            if (argv[i][2])
                incdirs[nincdirs++] = argv[i] + 2;
            else if (i + 1 < argc)
                incdirs[nincdirs++] = argv[++i];
            else {
                usage();
                return 2;
            }
        }
        else if (strcmp(argv[i], "--emit-c") == 0 && !file && i + 2 < argc) {
            emit = 1;
            file = argv[i + 1];
            out = argv[i + 2];
            i += 2;
        }
        else if (!file && argv[i][0] != '-')
            file = argv[i];
        else {
            usage();
            return 2;
        }
    }
    if (!file) {
        usage();
        return 2;
    }
    src = read_text(file, &len);
    if (!src) {
        fprintf(stderr, "%s: cannot read file\n", file);
        return 2;
    }
    prog = parse_program(src, len, file, &ar, &d);
    free(src);
    if (!prog) {
        diag_print(stderr, file, &d);
        rc = 1;
    } else if (parse_only) {
        rc = 0;
    } else if (!dump && ast_gate(prog, file, stderr)) {
        rc = 1;
    } else {
        CtCfg cfg;
        Node *x;

        cfg.incdirs = incdirs;
        cfg.nincdirs = nincdirs;
        cfg.fuel = fuel;
        x = ct_expand(prog, file, &cfg, &ar, stderr, &steps);
        if (stats)
            fprintf(stderr, "safec: compile-time steps: %llu (fuel budget %llu)\n", steps, fuel);
        if (!x) {
            rc = 1;
        } else if (dump) {
            ast_dump(stdout, x);
        } else if (oblig) {
            /* --check-obligations: type errors and obligation failures both make the exit status 1
               (review R4-08: a type error must not be hidden by the obligation result). The
               obligation check still runs so E3 and E4 can compare the engine's verdicts. */
            int terr = check_program(x, file, &ar, stderr);
            int oerr = obcheck_run(x, file, &ar, 1, stdout, stderr);

            rc = (terr > 0 || oerr != 0) ? 1 : 0;
        } else if (check_program(x, file, &ar, stderr) > 0) {
            rc = 1;
        } else if (!dump && !skip_borrow && obcheck_run(x, file, &ar, stats, stdout, stderr) != 0) {
            /* Every accepting path runs the obligations (--check, the default, and --emit-c), so
               a program accepted by `safec FILE` is one that --emit-c would lower. */
            rc = 1;
        } else if (emit) {
            char *c = lower_program(x, file, &ar, stderr);

            if (!c) {
                rc = 1;
            } else {
                if (write_text(out, c) != 0) {
                    fprintf(stderr, "%s: cannot write file\n", out);
                    rc = 2;
                }
                free(c);
            }
        }
    }
    arena_free(&ar);
    return rc;
}
