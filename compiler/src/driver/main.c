#include <stdio.h>
#include <string.h>

#include "cmds.h"
#include "options.h"
#include "sema/fsutil.h"
#include "session.h"
#include "version.h"
#include "build_id.h"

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

    fs_cache_enable(true);
    rc = options_parse(&o, argc, argv, stderr);
    if (rc) {
        /* options_parse fills o before it can fail: every --inject-diag,
           -I, -D, --cc-flag,... already pushed into an array, and the
           message about the bad option is the last thing it prints. Leaving
           without freeing leaked those arrays on every usage error (D-lower). */
        options_free(&o);
        return rc;
    }
    if (o.help) {
        options_usage(stdout);
        options_free(&o);
        return 0;
    }
    if (o.version) {
        printf("craft %s\n", sc_compiler_build_id);
        options_free(&o);
        return 0;
    }
    if (o.list_lints) {
        list_lints(&o);
        options_free(&o);
        return 0;
    }

    /* `-o OUT` means "produce a program", and only `build` produces one.
       Defaulting to `compile` in that case wrote the.sci and exited 0 with
       no binary, which reads as a silent failure. Without `-o` the default
       stays `compile` (resolve, then write the interface).
      `--dump-cinclude`, `--dump-hir`, `--dump-reqs`, `--dump-insts`,
      `--dump-sir`, `--explain-drops` (`--dump-drops`), `--dump-facts` and
      `--stats` are `check`'s options only (cmd_check.c); under the default
      `compile` they were accepted and silently ignored, so
      `craft --dump-consts x.craft` exited 0 and printed nothing. A
      command-line that asks for one of them and names no command means
      `check` (`--dump-cinclude` is also printed by an explicit `compile`,
      like `--dump-sci`). `--dump-reqs`/`--dump-insts` are the generics stage's generics
      stage dumps and `--dump-sir`/`--explain-drops`/`--dump-facts` are the borrow checker's
      checker dumps (`// dump: reqs|insts|sir|drops|facts` in the runner). */
    cmd = cmd_find(o.cmd ? o.cmd
                         : ((o.check || o.stats || o.dump_consts ||
                             o.dump_expanded || o.dump_layout_checks ||
                             o.dump_cinclude || o.dump_hir ||
                             o.dump_reqs || o.dump_insts ||
                             o.dump_sir || o.explain_drops || o.dump_facts ||
                             o.dump_core)
                                ? "check"
                                : (o.out ? "build" : "compile")));
    if (!cmd) {
        fprintf(stderr, "craft: error: unknown command %s\n", o.cmd);
        options_free(&o);
        return 2;
    }
    s = sess_new(&o);
    rc = cmd->run(s);
    sess_free(s);
    options_free(&o);
    return rc;
}
