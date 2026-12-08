#define _POSIX_C_SOURCE 200809L
#include "diag.h"
#include "harness.h"
#include "srcmap.h"
#include <stdlib.h>
#include <string.h>

static char *render(Diags *d, bool json) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, json);
    fclose(f);
    return buf;
}

int main(void) {
    SrcMap *m = srcmap_new();
    FileId fa = srcmap_add(m, "a.sc", "ab\ncd\n", 6);
    Diags *d;
    DiagId id, later;
    char *s;

    d = diags_new(m);
    id = diag_add(d, SEV_ERROR, 105, (Pos){fa, 3}, "boom");
    diag_note(d, id, (Pos){fa, 0}, "see here");
    diag_note(d, DIAG_NONE, (Pos){fa, 0}, "ignored");
    diag_fix(d, DIAG_NONE, (Pos){fa, 0}, (Pos){fa, 1}, "X", "ignored");
    diag_fix(d, id, (Pos){fa, 3}, (Pos){fa, 5}, "X", "replace it");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.sc:2:1: error: E105: boom\n"
                    "  a.sc:1:1: note: see here\n"
                    "  a.sc:2:1: fix: replace it (replace 2:1..2:3 with \"X\")\n");
    free(s);
    s = render(d, true);
    CHECK_EQ_STR(s, "{\"code\":\"E105\",\"severity\":\"error\",\"message\":\"boom\","
                    "\"span\":{\"file\":\"a.sc\",\"line\":2,\"col\":1},"
                    "\"notes\":[{\"message\":\"see here\",\"span\":{\"file\":\"a.sc\",\"line\":1,\"col\":1}}],"
                    "\"fix\":{\"message\":\"replace it\",\"span\":{\"file\":\"a.sc\",\"line\":2,\"col\":1},"
                    "\"end\":{\"line\":2,\"col\":3},\"replacement\":\"X\"}}\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    id = diag_add(d, SEV_ERROR, 1, (Pos){fa, 3}, "second");
    later = diag_add(d, SEV_ERROR, 2, (Pos){fa, 0}, "first");
    diag_note(d, id, (Pos){fa, 0}, "note on second");
    diag_note(d, later, (Pos){fa, 3}, "note on first");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.sc:1:1: error: E002: first\n"
                    "  a.sc:2:1: note: note on first\n"
                    "a.sc:2:1: error: E001: second\n"
                    "  a.sc:1:1: note: note on second\n");
    free(s);

    diags_free(d);

    d = diags_new(m);
    id = diag_add(d, SEV_ERROR, 1, (Pos){fa, 3}, "old id");
    diag_add(d, SEV_ERROR, 2, (Pos){fa, 0}, "another");
    diag_add(d, SEV_WARNING, 3, (Pos){fa, 0}, "third");
    diag_note(d, id, (Pos){fa, 0}, "later note");
    s = render(d, false);
    CHECK(strstr(s, "old id\n  a.sc:1:1: note: later note\n") != NULL);
    free(s);
    diags_free(d);

    srcmap_free(m);
    TEST_MAIN_END()
}
