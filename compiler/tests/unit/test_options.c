#include "harness.h"
#include "driver/options.h"

static int parse(Options *o, const char *a1, const char *a2, const char *a3) {
    char *argv[5];
    int argc = 0;
    int rc;

    argv[argc++] = "safec";
    if (a1) argv[argc++] = (char *)a1;
    if (a2) argv[argc++] = (char *)a2;
    if (a3) argv[argc++] = (char *)a3;
    argv[argc] = NULL;
    rc = options_parse(o, argc, argv, stderr);
    return rc;
}

int main(void) {
    Options o;

    CHECK_EQ_INT(parse(&o, NULL, NULL, NULL), 0);
    CHECK(o.cmd == NULL);
    CHECK_EQ_INT(o.nfiles, 0);
    CHECK(!o.json);

    CHECK_EQ_INT(parse(&o, "--json", "check", "a.sc"), 0);
    CHECK(o.json);
    CHECK_EQ_STR(o.cmd, "check");
    CHECK_EQ_INT(o.nfiles, 1);
    CHECK_EQ_STR(o.files[0], "a.sc");
    options_free(&o);

    CHECK_EQ_INT(parse(&o, "a.sc", NULL, NULL), 0);
    CHECK(o.cmd == NULL);
    CHECK_EQ_INT(o.nfiles, 1);
    options_free(&o);

    CHECK_EQ_INT(parse(&o, "--lint", "implicit_drop=deny", "a.sc"), 0);
    CHECK(o.lint_set[LINT_IMPLICIT_DROP]);
    CHECK_EQ_INT(o.lint[LINT_IMPLICIT_DROP], LINT_DENY);
    CHECK(!o.lint_set[LINT_UNWAITED_CHILD]);
    options_free(&o);

    CHECK_EQ_INT(parse(&o, "--inject-diag", "error:E1:0:x", "a.sc"), 0);
    CHECK_EQ_INT(o.ninject, 1);
    CHECK_EQ_STR(o.inject[0], "error:E1:0:x");
    options_free(&o);

    CHECK_EQ_INT(parse(&o, "--help", NULL, NULL), 0);
    CHECK(o.help);
    options_free(&o);
    CHECK_EQ_INT(parse(&o, "--version", NULL, NULL), 0);
    CHECK(o.version);
    options_free(&o);
    CHECK_EQ_INT(parse(&o, "--list-lints", NULL, NULL), 0);
    CHECK(o.list_lints);
    options_free(&o);

    CHECK_EQ_INT(parse(&o, "--nope", "a.sc", NULL), 2);
    CHECK_EQ_INT(parse(&o, "--lint", "nope=deny", NULL), 2);
    CHECK_EQ_INT(parse(&o, "--lint", "implicit_drop=loud", NULL), 2);
    CHECK_EQ_INT(parse(&o, "--lint", NULL, NULL), 2);
    CHECK_EQ_INT(parse(&o, "--lint=implicit_drop=deny", NULL, NULL), 2);
    CHECK_EQ_INT(parse(&o, "-I", "dir", NULL), 2);

    TEST_MAIN_END()
}
