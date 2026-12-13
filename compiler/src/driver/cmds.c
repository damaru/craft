#include "cmds.h"

#include "cmd_sema.h"

#include <stdio.h>
#include <string.h>

int cmd_pipeline(Session *s);

int cmd_unimplemented(Session *s) {
    const char *name = s->opt->cmd ? s->opt->cmd : "?";

    fprintf(stderr, "safec: error: %s: not implemented\n", name);
    return 2;
}

/* `debug` and `test_mode` are fields of the hashed text, and `--ptr-bits`
   is the one option that can be unhonourable; every command that checks or
   compiles goes through this one construction so the hash is the same. */
int cmd_target_cfg(const Options *o, TargetCfg *tcfg) {
    tcfg_host(tcfg);
    tcfg->debug = !o->release;
    tcfg->test_mode = o->test_mode;
    if (o->ptr_bits && tcfg_set(tcfg, "ptr-bits", o->ptr_bits) != 0) {
        fputs("safec: error: --ptr-bits needs 32 or 64\n", stderr);
        return 2;
    }
    return 0;
}

static const Cmd cmd_table[] = {
    { "compile", cmd_compile, "process a unit and write its interface" },
    { "check", cmd_check, "parse and check sources" },
    { "build", cmd_build, "build an executable" },
    { "link", cmd_unimplemented, "link objects into a program" },
    { "test", cmd_unimplemented, "run the program's tests" },
    { NULL, NULL, NULL },
};

const Cmd *cmd_next(const Cmd *prev) {
    const Cmd *next = prev ? prev + 1 : cmd_table;
    return next->name ? next : NULL;
}

const Cmd *cmd_find(const char *name) {
    for (const Cmd *c = cmd_table; c->name; c++)
        if (strcmp(c->name, name) == 0)
            return c;
    return NULL;
}
