#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "cctest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* D1 says every local is zero-initialised.  Nested aggregates are the hard
   case: `{0}` elides braces, `{{0}}` braces one level, and `{}` elides every
   brace but is C23-only.  The emitter must pick one spelling that is clean on
   every host compiler being targeted, so this test compiles each candidate
   against all nested shapes and prints the one that survives. */

typedef struct { const char *name; const char *types; const char *decl; const char *dim; } Shape;
typedef struct { const char *name; const char *init; } Form;

static const Shape shapes[] = {
    { "struct in struct",
      "struct sc_zi_in { int32_t a; int32_t b; };\n"
      "struct sc_zi_out { struct sc_zi_in i; int32_t n; };\n",
      "struct sc_zi_out", "" },
    { "array of structs",
      "struct sc_zi_in { int32_t a; int32_t b; };\n",
      "struct sc_zi_in", "[3]" },
    { "union",
      "union sc_zi_u { int32_t x; double d; };\n",
      "union sc_zi_u", "" },
    { "array of arrays",
      "",
      "int32_t", "[2][3]" },
    { "struct whose first member is an aggregate",
      "struct sc_zi_in { int32_t a; int32_t b; };\n"
      "struct sc_zi_first { struct sc_zi_in f; int32_t tail; };\n",
      "struct sc_zi_first", "" },
};
enum { NSHAPE = (int)(sizeof shapes / sizeof shapes[0]) };

static const Form forms[] = {
    { "braced-zero", "{0}" },
    { "nested-brace", "{{0}}" },
    { "empty-braces", "{}" },
};
enum { NFORM = (int)(sizeof forms / sizeof forms[0]) };

#define MAXCC 4

typedef struct { char cmd[256]; char real[512]; } Cc;

static bool resolve_cc(const char *cmd, char *out, size_t n) {
    char line[600];
    FILE *p;

    out[0] = '\0';
    snprintf(line, sizeof line, "command -v %s 2>/dev/null", cmd);
    p = popen(line, "r");
    if (!p)
        return false;
    if (fgets(out, (int)n, p)) {
        size_t k = strlen(out);

        while (k > 0 && (out[k - 1] == '\n' || out[k - 1] == '\r'))
            out[--k] = '\0';
    }
    pclose(p);
    return out[0] != '\0';
}

static int add_cc(Cc *v, int n, const char *cmd, bool force) {
    char real[512];

    if (!resolve_cc(cmd, real, sizeof real)) {
        if (!force || n >= MAXCC)
            return n;
        snprintf(v[n].cmd, sizeof v[n].cmd, "%s", cmd);
        v[n].real[0] = '\0';
        return n + 1;
    }
    for (int i = 0; i < n; i++)
        if (strcmp(v[i].real, real) == 0)
            return n;
    if (n >= MAXCC)
        return n;
    snprintf(v[n].cmd, sizeof v[n].cmd, "%s", cmd);
    snprintf(v[n].real, sizeof v[n].real, "%s", real);
    return n + 1;
}

static bool form_clean(const char *cc, const Shape *sh, const Form *fm, char *why, size_t wn) {
    static const char *const flags[] = {
        "-std=c99", "-Wall", "-Wextra", "-pedantic", "-Wmissing-braces",
    };
    Cct t;
    char src[4096];
    int rc;
    bool clean;

    why[0] = '\0';
    if (!cct_init(&t)) {
        snprintf(why, wn, "cannot reserve scratch paths");
        return false;
    }
    snprintf(src, sizeof src,
             "#include <stdint.h>\n%s\nstatic %s v%s = %s;\n"
             "int main(void) { (void)&v; return 0; }\n",
             sh->types, sh->decl, sh->dim, fm->init);
    setenv("CC", cc, 1);
    rc = cct_compile(&t, src, flags, sizeof flags / sizeof flags[0]);
    clean = rc == 0 && t.err_text != NULL && t.err_text[0] == '\0';
    if (!clean)
        snprintf(why, wn, "%s", t.err_text ? t.err_text : "(no diagnostics)");
    cct_free(&t);
    return clean;
}

int main(void) {
    Cc ccs[MAXCC];
    char *orig = getenv("CC");
    char *keep = orig ? cct_dup(orig) : NULL;
    const char *host = orig && *orig ? orig : "cc";
    bool form_ok[NFORM];
    char why_txt[MAXCC][NFORM][600];
    int ncc = 0, winner = -1;

    ncc = add_cc(ccs, ncc, host, true);
    if (strcmp(host, "gcc") != 0)
        ncc = add_cc(ccs, ncc, "gcc", false);
    if (strcmp(host, "clang") != 0)
        ncc = add_cc(ccs, ncc, "clang", false);
    CHECK(ncc >= 1);

    for (int f = 0; f < NFORM; f++) {
        form_ok[f] = true;
        for (int c = 0; c < MAXCC; c++)
            why_txt[c][f][0] = '\0';
    }

    for (int c = 0; c < ncc; c++) {
        printf("checking %s\n", ccs[c].cmd);
        for (int f = 0; f < NFORM; f++) {
            bool all = true;

            for (int s = 0; s < NSHAPE; s++) {
                char why[512];

                if (!form_clean(ccs[c].cmd, &shapes[s], &forms[f], why, sizeof why)) {
                    if (all)
                        snprintf(why_txt[c][f], sizeof why_txt[c][f], "%s: %s",
                                 shapes[s].name, why);
                    all = false;
                }
            }
            if (all) {
                printf("  clean: %s\n", forms[f].name);
            } else {
                form_ok[f] = false;
            }
        }
    }

    for (int f = 0; f < NFORM; f++) {
        if (form_ok[f]) {
            winner = f;
            break;
        }
    }
    CHECK(winner >= 0);
    if (winner >= 0) {
        printf("zero-init form: %s (%s)\n", forms[winner].name, forms[winner].init);
    } else {
        for (int c = 0; c < ncc; c++)
            for (int f = 0; f < NFORM; f++)
                if (why_txt[c][f][0] != '\0')
                    fprintf(stderr, "%s: %s rejected: %s\n",
                            ccs[c].cmd, forms[f].name, why_txt[c][f]);
    }

    if (keep != NULL) {
        setenv("CC", keep, 1);
        free(keep);
    } else {
        unsetenv("CC");
    }
    TEST_MAIN_END();
}
