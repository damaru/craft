#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "driver/options.h"
#include "driver/session.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static const char *write_temp(const char *text) {
    static char path[] = "/tmp/craft-sess-XXXXXX";
    int fd = mkstemp(path);
    FILE *f;

    CHECK(fd >= 0);
    f = fdopen(fd, "wb");
    fputs(text, f);
    fclose(f);
    return path;
}

int main(void) {
    Options o;
    Session *s;
    FileId id;
    const char *path;

    memset(&o, 0, sizeof o);
    s = sess_new(&o);
    CHECK(s->map != NULL);
    CHECK(s->diags != NULL);
    CHECK_EQ_INT(diags_lint_level(s->diags, LINT_IMPLICIT_DROP), LINT_NOTE);
    sess_free(s);

    o.lint_set[LINT_IMPLICIT_DROP] = true;
    o.lint[LINT_IMPLICIT_DROP] = LINT_DENY;
    o.lint_set[LINT_UNWAITED_CHILD] = true;
    o.lint[LINT_UNWAITED_CHILD] = LINT_ALLOW;
    s = sess_new(&o);
    CHECK_EQ_INT(diags_lint_level(s->diags, LINT_IMPLICIT_DROP), LINT_DENY);
    CHECK_EQ_INT(diags_lint_level(s->diags, LINT_UNWAITED_CHILD), LINT_ALLOW);
    CHECK_EQ_INT(diags_lint_level(s->diags, LINT_UNUSED_SCOPE_RESULT), LINT_WARN);
    sess_free(s);

    path = write_temp("hello\n");
    memset(&o, 0, sizeof o);
    s = sess_new(&o);
    CHECK(sess_load(s, path, &id));
    CHECK_EQ_INT(id, 0);
    CHECK_EQ_STR(srcmap_path(s->map, id), path);
    CHECK_EQ_INT(strlen(srcmap_text(s->map, id, NULL)), 6);
    sess_free(s);
    unlink(path);

    s = sess_new(&o);
    CHECK(!sess_load(s, "/nonexistent/craft-file.craft", &id));
    sess_free(s);

    TEST_MAIN_END()
}
