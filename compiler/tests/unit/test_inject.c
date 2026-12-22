#define _POSIX_C_SOURCE 200809L
#include "diag.h"
#include "harness.h"
#include "driver/inject.h"
#include "srcmap.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    Inject in;
    char err[128];
    SrcMap *m;
    Diags *d;
    FileId f;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    CHECK(inject_parse("error:E105:3:boom", &in, err, sizeof err));
    CHECK(!in.lint);
    CHECK_EQ_INT(in.sev, SEV_ERROR);
    CHECK_EQ_INT(in.code, 105);
    CHECK_EQ_INT(in.off, 3);
    CHECK_EQ_STR(in.msg, "boom");
    inject_free(&in);

    CHECK(inject_parse("warning:7:0:two: colons", &in, err, sizeof err));
    CHECK_EQ_INT(in.sev, SEV_WARNING);
    CHECK_EQ_INT(in.code, 7);
    CHECK_EQ_STR(in.msg, "two: colons");
    inject_free(&in);

    CHECK(inject_parse("note:E001:1:n", &in, err, sizeof err));
    CHECK_EQ_INT(in.sev, SEV_NOTE);
    CHECK_EQ_INT(in.code, 1);
    inject_free(&in);

    CHECK(inject_parse("lint:implicit_drop:5:dropped", &in, err, sizeof err));
    CHECK(in.lint);
    CHECK_EQ_INT(in.id, LINT_IMPLICIT_DROP);
    CHECK_EQ_INT(in.off, 5);
    CHECK_EQ_STR(in.msg, "dropped");
    inject_free(&in);

    CHECK(!inject_parse("nope", &in, err, sizeof err));
    CHECK(!inject_parse("bogus:E1:0:x", &in, err, sizeof err));
    CHECK(!inject_parse("error:zzz:0:x", &in, err, sizeof err));
    CHECK(!inject_parse("error:E1:zz:x", &in, err, sizeof err));
    CHECK(!inject_parse("lint:nope:0:x", &in, err, sizeof err));

    m = srcmap_new();
    f = srcmap_add(m, "a.craft", "ab\ncd\n", 6);
    d = diags_new(m);
    CHECK(inject_parse("error:E105:3:boom", &in, err, sizeof err));
    inject_apply(d, f, &in);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    mem = open_memstream(&buf, &len);
    diags_print(d, mem, false);
    fclose(mem);
    CHECK_EQ_STR(buf, "a.craft:2:1: error: E105: boom\n");
    free(buf);
    inject_free(&in);

    CHECK(inject_parse("lint:implicit_drop:0:dropped", &in, err, sizeof err));
    inject_apply(d, f, &in);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    CHECK_EQ_INT(diags_count(d, SEV_NOTE), 1);
    inject_free(&in);

    diags_free(d);
    srcmap_free(m);
    TEST_MAIN_END()
}
