/* obcheck.c - driver of the obligation check (M5): `safec --check-obligations FILE`.
 * Registers the predicate kinds, generates the obligations of every function and law of the
 * program, runs the engine and prints the results through the single printer. */
#include <stdio.h>

#include "borrow_oblig.h"
#include "laws.h"
#include "obcheck.h"
#include "oblig.h"
#include "range_oblig.h"

int obcheck_run(const Node *prog, const char *file, Arena *ar, int verbose, FILE *out, FILE *err)
{
    Engine e;
    int bad = 0;
    int nfail;

    oblig_init(&e);
    borrow_register(&e);
    range_register(&e);
    laws_register(&e, ar, prog);
    for (int i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == I_FN && it->b && !it->ct) {
            bad += borrow_gen(&e, ar, prog, it, file);
            range_gen(&e, it, file);
        } else if (it->kind == I_LAW && it->flag) {
            fprintf(err, "%s:%d: law '%s' not checked: its body has a type error (reported above)\n",
                    file, it->line, it->s);
        } else if (it->kind == I_LAW) {
            laws_add(&e, it, file);
        }
    }
    if (bad) {
        fprintf(err, "%d input error(s); obligations not checked\n", bad);
        oblig_free(&e);
        return 2;
    }
    oblig_run(&e);
    nfail = oblig_print(&e, verbose ? out : NULL, err);
    if (!nfail && verbose)
        fprintf(out, "ok: %d obligation(s) discharged\n", e.nob);
    oblig_free(&e);
    return nfail ? 1 : 0;
}
