#include "pipeline.h"

#include <stdio.h>
#include <stdlib.h>

#include "cmds.h"
#include "check/check.h"
#include "inject.h"
#include "stage_parse.h"

/* the generics stage's `generics` stage (gen_stage.c) and the borrow checker's `borrowck` stage
   (check_fn.c). This table drives the parser's parse-only modes; the check
   pipeline is cmd_check.c, which installs the type checker's typeck_plugin, the generics stage's
   generics_plugin and the borrow checker's borrowck_plugin and calls stage_generics_unit
   right after sema_check_unit. The rows keep the stage order the generics/borrowck
   plans name (generics after typeck, borrowck after generics) in the one
   table docs/architecture.md points to. */
int stage_generics_pipeline(Session *s, FileId root);

static Stage stages[] = {
    { "parse", stage_parse },
    { "generics", stage_generics_pipeline },
    { "borrowck", stage_check },
    { NULL, NULL },
};

static void free_injects(Inject *inj, size_t n) {
    for (size_t i = 0; i < n; i++)
        inject_free(&inj[i]);
    free(inj);
}

int cmd_pipeline(Session *s) {
    return pipeline_run(s);
}

int pipeline_run(Session *s) {
    const Options *o = s->opt;
    Inject *inj = NULL;
    FileId *roots;
    int status = 0;

    if (o->nfiles == 0) {
        fprintf(stderr, "craft: error: no input file\n");
        return 2;
    }

    if (o->ninject) {
        inj = xcalloc(o->ninject, sizeof *inj);
        for (size_t i = 0; i < o->ninject; i++) {
            char err[256];
            if (!inject_parse(o->inject[i], &inj[i], err, sizeof err)) {
                fprintf(stderr, "craft: error: %s\n", err);
                free_injects(inj, i);
                return 2;
            }
        }
    }

    roots = xmalloc(o->nfiles * sizeof *roots);
    for (size_t i = 0; i < o->nfiles; i++) {
        if (!sess_load(s, o->files[i], &roots[i])) {
            free(roots);
            free_injects(inj, o->ninject);
            return 2;
        }
    }

    for (size_t i = 0; i < o->ninject; i++) {
        size_t len = 0;
        (void)srcmap_text(s->map, roots[0], &len);
        if (inj[i].off > len) {
            fprintf(stderr, "craft: error: --inject-diag offset %u is past the end of %s\n",
                    (unsigned)inj[i].off, o->files[0]);
            free(roots);
            free_injects(inj, o->ninject);
            return 2;
        }
        inject_apply(s->diags, roots[0], &inj[i]);
    }

    for (size_t i = 0; i < o->nfiles && !status; i++) {
        for (Stage *st = stages; st->run; st++)
            if (st->run(s, roots[i])) {
                status = 1;
                break;
            }
    }

    diags_print(s->diags, o->json ? stdout : stderr, o->json);
    if (diags_count(s->diags, SEV_ERROR))
        status = 1;

    free(roots);
    free_injects(inj, o->ninject);
    return status;
}
