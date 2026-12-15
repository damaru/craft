#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdlib.h>
#include <unistd.h>

#include "lower/cwriter.h"
#include "lower/ctype.h"
#include "lower/emit_cinclude.h"
#include "lower/emit_foreign.h"
#include "lower/view.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/typeck.h"
#include "syntax/ast.h"
#include "syntax/parser.h"

/* n20/n22: foreign declaration sources and cinclude lowering.  The source
   declares a file-scope extern "C" function (source 3) and cinclude's
   <stdio.h> (source 2), whose printf must arrive only through the include. */

static HirUnit *load_source(Sema *s, const char *src) {
    char path[] = "/tmp/sc_cinc_XXXXXX";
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

static const HirExpr *find_call(const HirBlock *b);

static const HirExpr *find_call_expr(const HirExpr *e) {
    const HirExpr *const *v;
    const HirExpr *found;
    uint32_t n = 0, i;

    if (!e)
        return NULL;
    if (lv_expr_kind(e) == HX_CALL)
        return e;
    if ((found = find_call_expr(lv_expr_a(e))) != NULL)
        return found;
    if ((found = find_call_expr(lv_expr_b(e))) != NULL)
        return found;
    if ((found = find_call_expr(lv_expr_c(e))) != NULL)
        return found;
    v = lv_expr_list(e, &n);
    for (i = 0; i < n; i++)
        if ((found = find_call_expr(v[i])) != NULL)
            return found;
    return NULL;
}

static const HirExpr *find_call(const HirBlock *b) {
    const HirStmt *const *v;
    const HirExpr *found;
    uint32_t n = 0, i;

    if (!b)
        return NULL;
    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++) {
        if ((found = find_call_expr(lv_stmt_init(v[i]))) != NULL)
            return found;
        if ((found = find_call_expr(lv_stmt_cond(v[i]))) != NULL)
            return found;
    }
    return find_call_expr(lv_block_tail(b));
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static EmitCx make_cx(Sema *s, HirUnit *u, Cw **out) {
    struct Tc *tc = tc_for_sema(s);
    TyCtx *tctx = tc ? tc->tctx : NULL;
    Cw *w = cw_new(s->arena, s->map, srcmap_path(s->map, u->file), false);
    EmitCx cx;

    memset(&cx, 0, sizeof cx);
    if (tctx)
        ctype_bind(w, tctx, NULL);
    cx.tc = tc;
    cx.w = w;
    cx.tctx = tctx;
    cx.sema = s;
    /* The expressions driven here come from a function body, so the context
       has the indentation emit_fn gives it.  The call renderer reads it to
       tell a body (where a call is an ordinary expression) from a file-scope
       initialiser (where C99 6.6p7 demands a constant expression, ISS-190b). */
    cx.indent = 1;
    *out = w;
    return cx;
}

static const char *src_main =
    "use io = cinclude(\"stdio.h\");\n"
    "extern \"C\" {\n"
    "    fn udemo_fn(a: i32, b: f32) -> i32;\n"
    "}\n"
    "fn f(s: ptr const c_char, a: i8, b: f32) -> c_int {\n"
    "    const r: c_int = io.printf(\"lit %d %f\", a, b);\n"
    "    return r;\n"
    "}\n"
    "fn main() -> i32 { return 0; }\n";

static int test_main_slice(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    Cw *w;
    EmitCx cx;
    char *out;
    const HirDef *fdef;
    const HirExpr *call;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    if (!prelude_load(s)) {
        sema_free(s);
        return 0;                    /* no source tree: nothing to test */
    }
    u = load_source(s, src_main);
    CHECK(u != NULL);
    if (!u) {
        sema_free(s);
        return 0;
    }
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);

    cx = make_cx(s, u, &w);
    CHECK(emit_cinclude(&cx, u));
    out = render(w);
    CHECK(strstr(out, "#include \"stdio.h\"\n") != NULL);
    CHECK(strstr(out, "printf") == NULL);     /* the include supplies it */
    free(out);

    CHECK(emit_foreign_protos(&cx, u));
    out = render(w);
    CHECK(strstr(out, "int32_t udemo_fn(int32_t, float);\n") != NULL);
    CHECK(strstr(out, "printf") == NULL);     /* Q65: no generated prototype */
    free(out);

    fdef = scope_member(u->scope, intern(s->in, "f", 1));
    CHECK(fdef != NULL);
    if (fdef) {
        call = find_call(lv_fn_body(fdef));
        CHECK(call != NULL);
        if (call) {
            /* B3: exercise the real call path, which shares the promotion
               table with the rest of the emitter.  The i8 promotes to int,
               the f32 to double, and the str literal goes through the modern
               sc_str_from_c spelling, not the old (sc_str){...} composite. */
            CHECK(emit_expr(&cx, call));
            out = render(w);
            CHECK(strstr(out, "printf(sc_cstr(sc_str_from_c(\"lit %d %f\")), "
                              "(int)(p_a), (double)(p_b))") != NULL);
            CHECK(strstr(out, "(sc_str){") == NULL);
            free(out);
        }
    }
    sema_free(s);
    return 0;
}

/* ISS-664: a header that is not in the C99 table is still emitted as the
   `#include` the source wrote, in the same form and order (Q65).  Only a
   record with no header name is un-emittable. */
static int test_unwhitelisted(void) {
    static const char *src =
        "use bad = cinclude(\"unistd.h\");\n"
        "fn main() -> i32 { return 0; }\n";
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    Cw *w;
    EmitCx cx;
    char *out;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    if (!prelude_load(s)) {
        sema_free(s);
        return 0;
    }
    u = load_source(s, src);
    CHECK(u != NULL);
    if (!u) {
        sema_free(s);
        return 0;
    }
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    cx = make_cx(s, u, &w);
    CHECK(emit_cinclude(&cx, u));
    out = render(w);
    CHECK(out != NULL);
    if (out) {
        CHECK(strstr(out, "#include \"unistd.h\"\n") != NULL);
        free(out);
    }
    sema_free(s);
    return 0;
}

int main(void) {
    test_main_slice();
    test_unwhitelisted();
    TEST_MAIN_END()
}
