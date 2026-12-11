#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "lower/cwriter.h"
#include "lower/emit.h"

/* B4: two distinct literals that hash to the same 64-bit name must not merge.
   The test shortens the hash to one bit so a collision is guaranteed, then
   checks that the second literal gets a suffixed name and its own array, while
   a genuine repeat of the first still reuses its name. */

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

/* Checks that `expr` (sc_str_lit(NAME, n)) has a matching array definition. */
static void has_def(const char *out, const char *expr) {
    const char *b = strstr(expr, "sc_slit_");
    const char *e = b ? strchr(b, ',') : NULL;
    char pat[80];
    size_t len;

    CHECK(b && e && e > b);
    if (!b || !e || e <= b)
        return;
    len = (size_t)(e - b);
    CHECK(len + 3 < sizeof pat);
    memcpy(pat, b, len);
    memcpy(pat + len, "[]", 3);
    CHECK(strstr(out, pat) != NULL);
}

int main(void) {
    Arena *a = arena_new();
    EmitCx cx;
    Cw *w;
    static const unsigned char b0[] = { 0x01 };
    static const unsigned char b1[] = { 0x02 };
    static const unsigned char b2[] = { 0x03 };
    const char *n0, *n1, *n2, *again;
    char *out;

    memset(&cx, 0, sizeof cx);
    w = cw_new(a, NULL, "x.sf", false);
    cx.w = w;

    emit_str_lit_hash_bits(1);   /* force collisions */
    n0 = emit_str_lit(&cx, b0, sizeof b0);
    n1 = emit_str_lit(&cx, b1, sizeof b1);
    n2 = emit_str_lit(&cx, b2, sizeof b2);

    CHECK(n0 && n1 && n2);
    CHECK(strcmp(n0, n1) != 0);
    CHECK(strcmp(n0, n2) != 0);
    CHECK(strcmp(n1, n2) != 0);

    /* A repeat of the same bytes reuses its name and adds no second array. */
    again = emit_str_lit(&cx, b0, sizeof b0);
    CHECK(strcmp(again, n0) == 0);

    out = render(w);
    has_def(out, n0);
    has_def(out, n1);
    has_def(out, n2);
    /* Three distinct literals in at most two hash buckets guarantee a
       collision, which must surface as a _2 suffix rather than a merge. */
    CHECK(strstr(out, "_2[]") != NULL);
    free(out);

    emit_str_lit_hash_bits(0);   /* restore the full 64-bit width */
    arena_free(a);
    TEST_MAIN_END();
}
