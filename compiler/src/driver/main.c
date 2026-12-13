#include <stdio.h>
#include <string.h>

#include "cmds.h"
#include "options.h"
#include "session.h"
#include "version.h"

static void list_lints(const Options *o) {
    for (LintId id = 0; id < LINT_COUNT; id++) {
        LintLevel lv = o->lint_set[id] ? o->lint[id] : lint_default(id);
        printf("%s %s\n", lint_name(id), lint_level_name(lv));
    }
}

int main(int argc, char **argv) {
    Options o;
    const Cmd *cmd;
    Session *s;
    int rc;

    rc = options_parse(&o, argc, argv, stderr);
    if (rc) {
        /* options_parse() fills o before it can fail: every --inject-diag,
           -I, -D, --cc-flag, ... already pushed into an array, and the
           message about the bad option is the last thing it prints.  Leaving
           without freeing leaked those arrays on every usage error (D-M6). */
        options_free(&o);
        return rc;
    }
    if (o.help) {
        options_usage(stdout);
        options_free(&o);
        return 0;
    }
    if (o.version) {
        printf("safec %s\n", SAFEC_VERSION);
        options_free(&o);
        return 0;
    }
    if (o.list_lints) {
        list_lints(&o);
        options_free(&o);
        return 0;
    }

    /* `-o OUT` means "produce a program", and only `build` produces one.
       Defaulting to `compile` in that case wrote the .sci and exited 0 with
       no binary, which reads as a silent failure.  Without `-o` the default
       stays `compile` (resolve, then write the interface). */
    cmd = cmd_find(o.cmd ? o.cmd
                         : (o.check ? "check" : (o.out ? "build" : "compile")));
    if (!cmd) {
        fprintf(stderr, "safec: error: unknown command %s\n", o.cmd);
        options_free(&o);
        return 2;
    }
    s = sess_new(&o);
    rc = cmd->run(s);
    sess_free(s);
    options_free(&o);
    return rc;
}
