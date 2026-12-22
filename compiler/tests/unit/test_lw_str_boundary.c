#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdlib.h>
#include <unistd.h>

#include "base/arena.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "lower/view.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/typeck.h"

#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/ast.h"
#include "syntax/parser.h"
/* n24: the `str` <-> C `char *` boundary.  A `str` argument to a foreign
   `ptr (const) c_char` parameter must be emitted as sc_cstr(...) (fixed and
   variadic), and a foreign call returning `ptr (const) c_char` used as a
   `str` must be wrapped in sc_str_from_c(...).  Assertions are on the C text,
   not on the exit status. */

static HirUnit *load_source(Sema *s, const char *src) {
    char path[] = "/tmp/sc_strb_XXXXXX";
    int fd = mkstemp(path);
    FILE *f;
    HirUnit *u;

    if (fd < 0)
        return NULL;
    f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        unlink(path);
        return NULL;
    }
    fwrite(src, 1, strlen(src), f);
    fclose(f);
    u = sema_load_main(s, path);
    unlink(path);
    return u;
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static void has(const char *hay, const char *needle) {
    if (strstr(hay, needle) == NULL) {
        fprintf(stderr, "%s: missing \"%s\"\n--- output ---\n%s\n", __FILE__,
                needle, hay);
        sc_fails++;
    }
}

static const char *src =
    "use io = cinclude(\"stdio.h\");\n"
    "extern \"C\" {\n"
    "    fn n24_c_name() -> ptr const c_char;\n"
    "}\n"
    "fn keep(s: str) -> i32 { return 0; }\n"
    "fn show(s: str) -> c_int {\n"
    "    const a: c_int = io.puts(s);\n"
    "    const b: c_int = io.printf(s, s);\n"
    "    return a + b;\n"
    "}\n"
    "fn from_c() -> str {\n"
    "    const t: str = n24_c_name();\n"
    "    return t;\n"
    "}\n"
    "fn nul_lit() -> i32 { return keep(\"a\\0b\"); }\n"
    "fn main() -> i32 { return 0; }\n";

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    Tc *tc;
    Arena *a;
    Cw *w;
    char *out;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    if (!prelude_load(s)) {
        sema_free(s);
        return 0;                    /* no source tree: nothing to test */
    }
    u = load_source(s, src);
    CHECK(u != NULL);
    if (!u) {
        sema_free(s);
        return 0;
    }
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);

    tc = tc_for_sema(s);
    CHECK(tc != NULL);
    a = arena_new();
    w = cw_new(a, s->map, "str_boundary.craft", true);
    CHECK(emit_unit(w, tc, u, NULL));
    out = render(w);

    /* str -> ptr const c_char: converted at the argument site, keyed on the
       declared parameter type, for both a fixed and a variadic position */
    has(out, "const int l_a = puts(sc_cstr(p_s));");
    has(out, "const int l_b = printf(sc_cstr(p_s), sc_cstr(p_s));");
    /* ptr const c_char -> str: wrapped at the foreign call's result */
    has(out, "sc_str_from_c(n24_c_name())");
    /* an embedded NUL cannot survive sc_str_from_c/strlen, so the literal
       becomes a file-scope byte array with an explicit length */
    has(out, "static const char sc_slit_");
    has(out, "sc_str_lit(sc_slit_");

    free(out);
    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
