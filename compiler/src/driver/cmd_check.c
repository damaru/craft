#include "cmd_sema.h"

#include <stdio.h>

#include "diag.h"
#include "options.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "session.h"

int cmd_check(Session *s) {
    SemaOpts so;
    Sema *sema;
    HirUnit *u;
    int rc;

    if (!s || !s->opt || !s->opt->nfiles) {
        fputs("safec: error: check: no input file\n", stderr);
        return 2;
    }
    so = (SemaOpts){ 0 };
    so.json = s->opt->json;
    sema = sema_new(&so);
    u = sema_load_main(sema, s->opt->files[0]);
    if (!u) {
        diags_print(sema->diags, stderr, s->opt->json);
        sema_free(sema);
        return 2;
    }
    rc = unit_process(sema, u);
    diags_print(sema->diags, stderr, s->opt->json);
    sema_free(sema);
    return rc == 0 ? 0 : 1;
}
