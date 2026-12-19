#include "j.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *path = NULL;
    const char *prelude_path = NULL;
    bool strict_proved = false;
    bool dump_c99 = false;
    int i;
    JSx *root;
    JEnv env;
    bool all_ok = true;
    size_t k, assuming_cnt = 0;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--prelude") == 0 && i + 1 < argc) {
            prelude_path = argv[++i];
        } else if (strcmp(argv[i], "--json") == 0) {
            /* accepted */
        } else if (strcmp(argv[i], "--require=proved-strict") == 0) {
            strict_proved = true;
        } else if (strcmp(argv[i], "--require=proved") == 0) {
            strict_proved = false;
        } else if (strcmp(argv[i], "--dump-c99-axioms") == 0) {
            dump_c99 = true;
        } else {
            path = argv[i];
        }
    }
    if (dump_c99) {
        printf("c99-axioms: two's-complement wrapping arithmetic, trap-on-div0, trap-on-signed-min-div-neg1, trap-on-overshift\n");
        if (!path)
            return 0;
    }
    if (!path) {
        fprintf(stderr, "usage: judge [--prelude PATH] [--require=proved|proved-strict] [--dump-c99-axioms] [--json] FILE.core\n");
        return 2;
    }

    root = j_parse_file(path);
    if (!root) {
        fprintf(stderr, "judge: cannot read or parse %s\n", path);
        return 2;
    }
    if (!j_load_env(root, &env)) {
        fprintf(stderr, "judge: invalid core file header in %s\n", path);
        j_sx_free(root);
        return 2;
    }

    if (prelude_path) {
        char actual[65];
        if (!j_sha256_file(prelude_path, actual)) {
            fprintf(stderr, "judge: cannot read prelude file %s\n", prelude_path);
            j_env_free(&env);
            j_sx_free(root);
            return 2;
        }
        if (env.prelude_sha[0] && strcmp(actual, env.prelude_sha) != 0) {
            printf("prelude: FAIL sha256 mismatch (expected %s, got %s)\n",
                   env.prelude_sha, actual);
            all_ok = false;
        }
    }

    for (k = 0; k < env.nlaws; k++) {
        const JLaw *l = &env.laws[k];
        const char *why = NULL;
        int r = j_check_law(&env, l, &why);
        if (r == 0) {
            printf("law %s: ok\n", l->name);
            if (l->nclaims > 0) {
                size_t j;
                assuming_cnt++;
                printf("assumes %s:", l->name);
                for (j = 0; j < l->nclaims; j++)
                    printf("%s %s", j ? "," : "", l->claims[j]);
                printf("\n");
                if (strict_proved)
                    all_ok = false;
            }
        } else if (r > 0) {
            printf("law %s: open\n", l->name);
            all_ok = false;
        } else {
            printf("law %s: FAIL %s\n", l->name, why ? why : "rejected");
            all_ok = false;
        }
    }

    for (k = 0; k < env.ncerts; k++) {
        const char *why = NULL;
        if (j_check_cert(&env.certs[k], &why)) {
            printf("discharge %llu: derivation confirmed\n", (unsigned long long)env.certs[k].id);
        } else {
            printf("discharge %llu: rejected %s\n", (unsigned long long)env.certs[k].id, why ? why : "invalid");
            all_ok = false;
        }
    }

    printf("%s\n", all_ok ? "ALL PROOFS CHECK" : "SOME PROOFS FAIL");
    printf("requires discharges: main checker only\n");
    printf("%lu laws proved assuming; assumptions:\n", (unsigned long)assuming_cnt);

    j_env_free(&env);
    j_sx_free(root);
    return all_ok ? 0 : 1;
}
