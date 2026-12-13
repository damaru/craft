#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "driver/paths.h"
#include "sema/fsutil.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* paths_find() takes the program's own path so it can look for the toolchain
 * root beside the binary.  `build` used to pass NULL there, which loses that
 * clue entirely: without it the search falls back to /proc/self/exe and then
 * to the working directory (D-M2).  A relocated tree with the marker
 * distribution and a stand-in binary proves the argument is used. */

static const char *tmpdir(void) {
    const char *t = getenv("TMPDIR");

    return t && *t ? t : "/tmp";
}

static void drop_paths(Paths *p) {
    free(p->root);
    free(p->target_dir);
    free(p->std_dir);
    free(p->prelude_dir);
    free(p->rt_include);
    free(p->rt_lib);
    memset(p, 0, sizeof *p);
}

int main(void) {
    char tmpl[512];
    char *tree, *bin, *compiler, *marker, *exe, *want, *real;
    Paths p;

    /* $SAFEC_HOME wins over the exe-relative search, and the suite exports
       it; this test is about the latter. */
    unsetenv("SAFEC_HOME");
    snprintf(tmpl, sizeof tmpl, "%s/safec-pathcheck-XXXXXX", tmpdir());
    tree = mkdtemp(tmpl);
    if (!tree) {
        CHECK(!"mkdtemp");
        TEST_MAIN_END();
    }
    bin = fs_join(tree, "bin");
    compiler = fs_join(tree, "compiler");
    /* root_from() accepts a directory holding any one of the four. */
    marker = fs_join(compiler, "prelude");
    exe = fs_join(bin, "safec");

    CHECK(fs_mkdirs(bin) == 0);
    CHECK(fs_mkdirs(marker) == 0);
    {
        FILE *f = fopen(exe, "w");

        CHECK(f != NULL);
        if (f)
            fclose(f);
    }

    memset(&p, 0, sizeof p);
    CHECK(paths_find(exe, &p));
    /* The root is the compiler/ directory one step down from bin/. */
    real = fs_realpath(compiler);
    CHECK(real != NULL);
    if (p.root && real) {
        CHECK_EQ_STR(p.root, real);
        want = fs_join(real, "std");
        CHECK_EQ_STR(p.std_dir, want);
        free(want);
    }
    drop_paths(&p);
    free(real);

    /* NULL argv0 cannot find this tree: the exe-relative search has nothing to
       search near, so the answer comes from /proc/self/exe or the working
       directory, never from the directory the program was started from. */
    memset(&p, 0, sizeof p);
    if (paths_find(NULL, &p)) {
        CHECK(p.root != NULL);
        CHECK(strncmp(p.root, tree, strlen(tree)) != 0);
        drop_paths(&p);
    }

    unlink(exe);
    rmdir(marker);
    rmdir(compiler);
    rmdir(bin);
    rmdir(tree);
    free(exe);
    free(marker);
    free(compiler);
    free(bin);
    TEST_MAIN_END();
}
