#include "harness.h"
#include "driver/options.h"

#include <string.h>

static int parse(Options *o, const char *a1, const char *a2, const char *a3) {
    char *argv[5];
    int argc = 0;
    int rc;

    options_free(o);
    argv[argc++] = "craft";
    if (a1) argv[argc++] = (char *)a1;
    if (a2) argv[argc++] = (char *)a2;
    if (a3) argv[argc++] = (char *)a3;
    argv[argc] = NULL;
    rc = options_parse(o, argc, argv, stderr);
    return rc;
}

int main(void) {
    {
        Options o = { 0 };

        CHECK_EQ_INT(parse(&o, NULL, NULL, NULL), 0);
        CHECK(o.cmd == NULL);
        CHECK_EQ_INT(o.nfiles, 0);
        CHECK(!o.json);
        options_free(&o);
    }
    {
        Options o = { 0 };

        CHECK_EQ_INT(parse(&o, "--json", "check", "a.craft"), 0);
        CHECK(o.json);
        CHECK_EQ_STR(o.cmd, "check");
        CHECK_EQ_INT(o.nfiles, 1);
        CHECK_EQ_STR(o.files[0], "a.craft");
        options_free(&o);
    }
    {
        Options o = { 0 };

        CHECK_EQ_INT(parse(&o, "compile", "--parse-only", "a.craft"), 0);
        CHECK_EQ_STR(o.cmd, "compile");
        CHECK(o.parse_only);
        options_free(&o);
    }
    {
        Options o = { 0 };

        CHECK_EQ_INT(parse(&o, "--nope", "a.craft", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--lint", "nope=deny", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--lint", "implicit_drop=loud", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--lint", NULL, NULL), 2);
        CHECK_EQ_INT(parse(&o, "--lint=implicit_drop=deny", NULL, NULL), 0);
        options_free(&o);
    }
    {
        Options o = { 0 };

        CHECK_EQ_INT(parse(&o, "-I", "dir", NULL), 0);
        CHECK_EQ_INT((int)o.nincdirs, 1);
        CHECK_EQ_STR(o.incdirs[0], "dir");
        CHECK_EQ_INT(parse(&o, "--fuel", "nope", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--fuel", "1000", NULL), 0);
        CHECK_EQ_INT((long long)o.fuel, 1000);
        CHECK_EQ_INT(o.jobs, 1);
        CHECK_EQ_INT(parse(&o, "--jobs", "4", NULL), 0);
        CHECK_EQ_INT(o.jobs, 4);
        CHECK_EQ_INT(parse(&o, "-j", "2", NULL), 0);
        CHECK_EQ_INT(o.jobs, 2);
        CHECK_EQ_INT(parse(&o, "-j3", NULL, NULL), 0);
        CHECK_EQ_INT(o.jobs, 3);
        CHECK_EQ_INT(parse(&o, "--jobs=8", NULL, NULL), 0);
        CHECK_EQ_INT(o.jobs, 8);
        CHECK_EQ_INT(parse(&o, "--jobs", "0", NULL), 2);
        CHECK_EQ_INT(parse(&o, "-j", "x", NULL), 2);
        CHECK_EQ_INT(parse(&o, "-j", NULL, NULL), 2);
        CHECK_EQ_INT(parse(&o, "--no-rebuild", "--test-mode", NULL), 0);
        CHECK(o.no_rebuild && o.test_mode);
        CHECK_EQ_INT(parse(&o, "--stop-after", "resolve", NULL), 0);
        CHECK_EQ_STR(o.stop_after, "resolve");
        CHECK_EQ_INT(parse(&o, "--stop-after=ct", NULL, NULL), 0);
        CHECK_EQ_STR(o.stop_after, "ct");
        CHECK_EQ_INT(parse(&o, "--fuel=5", NULL, NULL), 0);
        CHECK_EQ_INT((long long)o.fuel, 5);
        CHECK_EQ_INT(parse(&o, "--std-dir=/tmp/std", NULL, NULL), 0);
        CHECK_EQ_STR(o.std_dir, "/tmp/std");
        CHECK_EQ_INT(parse(&o, "-I=/tmp/inc", NULL, NULL), 0);
        CHECK_EQ_INT((int)o.nincdirs, 1);
        CHECK_EQ_STR(o.incdirs[0], "/tmp/inc");
        options_free(&o);
    }
    {
        Options o = { 0 };
        size_t n;

        /* ISS-203: --sci-dir is resolved once at parse time; a relative
           value that climbs above the working directory is a usage error. */
        CHECK_EQ_INT(parse(&o, "--sci-dir", "/tmp/a/../b", NULL), 0);
        CHECK_EQ_STR(o.sci_dir, "/tmp/b");
        CHECK_EQ_INT(parse(&o, "--sci-dir", "x/../y", NULL), 0);
        n = strlen(o.sci_dir);
        CHECK(o.sci_dir[0] == '/');
        CHECK(n >= 2 && strcmp(o.sci_dir + n - 2, "/y") == 0);
        CHECK_EQ_INT(parse(&o, "--sci-dir", "../escape", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--sci-dir", "a/../../escape", NULL), 2);
        CHECK_EQ_INT(parse(&o, "--sci-dir", "", NULL), 2);
        options_free(&o);
    }

    TEST_MAIN_END()
}
