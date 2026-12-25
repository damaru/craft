#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "driver/build_id.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/prelude.h"
#include "sema/interface.h"
#include "sema/sci_doc.h"
#include "sema/sexp.h"
#include "sema/fsutil.h"
#include "sema/sci_sections.h"
#include "ct/ct.h"
#include "diag.h"
#include "strbuf.h"
#include "arena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int x_seen;

static int x_write(Sema *s, const HirUnit *u, Sb *out) {
    Arena *a = arena_new();
    SexpNode *alpha[2], *beta[2], *kids[2], *form, *head;

    (void)s;
    (void)u;
    alpha[0] = sexp_make_atom(a, "alpha");
    alpha[1] = sexp_make_atom(a, "7");
    beta[0] = sexp_make_atom(a, "beta");
    beta[1] = sexp_make_string(a, "two words", 9);
    kids[0] = sexp_make_list(a, alpha, 2);
    kids[1] = sexp_make_list(a, beta, 2);
    head = sexp_make_atom(a, "@x-test");
    form = sexp_make_list(a, (SexpNode *[]){ head, kids[0], kids[1] }, 3);
    sexp_write(out, form);
    sb_putc(out, '\n');
    arena_free(a);
    return 0;
}

static int x_read(Sema *s, Module *m, const SexpNode *sec) {
    const SexpNode *a = sexp_child(sec, 1), *b = sexp_child(sec, 2);
    uint64_t v;
    size_t n = 0;
    const char *txt;

    (void)s;
    (void)m;
    if (!sexp_is_atom(sexp_head(sec), "@x-test") || !a || !b)
        return -1;
    if (!sexp_is_atom(sexp_head(a), "alpha") || !sexp_u64(sexp_child(a, 1), &v) || v != 7)
        return -1;
    if (!sexp_is_atom(sexp_head(b), "beta"))
        return -1;
    txt = sexp_str_data(sexp_child(b, 1), &n);
    if (!txt || n != 9 || memcmp(txt, "two words", 9) != 0)
        return -1;
    x_seen++;
    return 0;
}

static int spit(const char *path, const char *text, size_t n) {
    FILE *f = fopen(path, "wb");
    int rc;

    if (!f)
        return -1;
    rc = fwrite(text, 1, n, f) == n ? 0 : -1;
    return fclose(f) == 0 ? rc : -1;
}

static HirTy *prim(Sema *s, const char *name) {
    HirTy *t = hty_new(s, HT_NAME, (Pos){ 0, 0 });

    t->def = prelude_prim(s, intern(s->in, name, strlen(name)));
    return t;
}

static HirDef *def_new(Sema *s, HirUnit *u, DefKind kind, const char *name, uint32_t flags) {
    HirDef *d = hdef_new(s, kind, intern(s->in, name, strlen(name)), (Pos){ 0, 0 }, u);

    d->flags |= flags;
    return d;
}

static void def_push(Sema *s, HirUnit *u, HirDef *d) {
    HirDef **v = arena_alloc(s->arena, (u->items.n + 1) * sizeof *v);

    if (u->items.n)
        memcpy(v, u->items.v, u->items.n * sizeof *v);
    v[u->items.n++] = d;
    u->items.v = v;
}

static void add_synthetic_defs(Sema *s, HirUnit *u) {
    HirDef *d, *p;

    d = def_new(s, u, DK_FOREIGN_FN, "cputs", DF_PUB | DF_UNSAFE | DF_FOREIGN);
    d->as.fn.ret = prim(s, "i32");
    d->as.fn.cname = "puts";
    p = def_new(s, u, DK_PARAM, "s", 0);
    p->as.local.ty = prim(s, "i32");
    d->as.fn.params.v = arena_alloc(s->arena, sizeof *d->as.fn.params.v);
    d->as.fn.params.v[0] = p;
    d->as.fn.params.n = 1;
    def_push(s, u, d);

    d = def_new(s, u, DK_FOREIGN_TYPE, "FILE", DF_PUB | DF_FOREIGN);
    def_push(s, u, d);

    d = def_new(s, u, DK_REQ_OP, "hash", DF_PUB);
    def_push(s, u, d);
}

static void add_synthetic_import(Sema *s, HirUnit *u) {
    Module *m = arena_alloc(s->arena, sizeof *m);
    ImportRec *ir = arena_alloc(s->arena, sizeof *ir);

    m->path = "/tmp/craft-import-other/other.craft";
    m->real = m->path;
    m->rel = "other.craft";
    m->root = "file";
    memset(ir, 0, sizeof *ir);
    ir->mod = m;
    u->imports = ir;
    u->nimports = 1;
}

static const char *rich_src =
    "pragma(packed) pragma(align(8))\n"
    "pub struct S { pub x: i32, y: u32 }\n"
    "pub struct Pair(K: type, V: type) { key: K, value: V }\n"
    "pub struct Types { p: ptr u8, a: [4]i32, s: []u8, t: (i32, u8) }\n"
    "pub struct Arr(const N: usize) { a: [N]i32 }\n"
    "pub union U { i: u32, f: f32 }\n"
    "pub enum E: u8 { A, B = 5, C }\n"
    "pub type Alias = u64;\n"
    "pub const C: i32 = 3;\n"
    "pub var V: u64 = 7;\n"
    "pub fn f(a: i32) -> i32 { return a; }\n"
    "pub unsafe fn raw(p: ptr u8) -> void { }\n"
    "pub fn S.get(self: ref(S)) -> i32 { return 1; }\n"
    "pub fn gen(T: type, x: T) -> T { return x; }\n"
    "pub protocol Req(T: type, out U: type) { fn op(x: ref(T)) -> U; }\n"
    "implement Req(u32) { const op = f; }\n"
    "pub theorem L(x: u32) -> x >= 0 by proof;\n"
    "fn hidden_fn() { }\n";

static void check_tags(const char *t) {
    static const char *const tags[] = {
        "(sci 3)", "(@unit", "(unit \"", "(src \"", "(@config", "(config (hash",
        "(@imports", "(import ", "(@decls", "(hidden hidden_fn fn)",
        "(struct pub S ", "(struct pub Pair ", "(struct pub Types ", "(struct pub Arr ",
        "(union pub U ", "(enum pub E ", "(alias pub Alias ", "(fn pub f ",
        "(method pub get ", "(foreign pub cputs ", "(foreign type pub FILE ",
        "(const pub C ", "(var pub V ", "(protocol pub Req ",
        "(out 2)",  /* ISS-681: the `out` parameter mask of a protocol */
        "(implement (req ", "(law pub L ", "(mode proof)", "(req-op hash req-op)",
        "(field pub x (ty (prim i32)))",
        "(generics (tparam K) (tparam V))", "(variant B (payload) (expr 5))",
        /* `ptr u8` keeps its constructor: a prefix type has no `def` in HIR,
           and writing it as `(anon ...)` lost the operator entirely (ISS-146). */
        "(ctor ptr (prim u8))", "(array ", "(slice ", "(tuple ", "(name \"", "(param ",
        "(cparam N (prim usize))", "(var N)", "(payload)", "(prereq)",
    };
    size_t i;

    for (i = 0; i < sizeof tags / sizeof tags[0]; i++)
        if (!strstr(t, tags[i])) {
            fprintf(stderr, "%s:%d: missing tag %s\n", __FILE__, __LINE__, tags[i]);
            sc_fails++;
        }
}

int main(void) {
    char dir[] = "/tmp/craft-sci-XXXXXX";
    char src[512], sci1[512], sci2[512], sci3[512], bad[512];
    char *text, *t2;
    size_t n1 = 0, n2 = 0;
    Sema *s;
    HirUnit *u;
    Sci *sc;
    FILE *f;
    Sb rw, fw;
    const SexpSection *zs, *xs;
    static const char *unknown = "(@z-unknown keep   this  extra)";
    int i;

    CHECK(iface_register_kind("@x-test", x_write, x_read) == 0);
    CHECK(mkdtemp(dir) != NULL);
    snprintf(src, sizeof src, "%s/unit.craft", dir);
    snprintf(sci1, sizeof sci1, "%s/unit.crafti", dir);
    snprintf(sci2, sizeof sci2, "%s/unit2.crafti", dir);
    snprintf(sci3, sizeof sci3, "%s/combined.crafti", dir);
    snprintf(bad, sizeof bad, "%s/bad.crafti", dir);
    CHECK(spit(src, rich_src, strlen(rich_src)) == 0);

    s = sema_new(NULL);
    CHECK(prelude_load(s) >= 0);
    ct_install(s);
    u = sema_load_main(s, src);
    CHECK(u != NULL);
    if (!u) {
        sema_free(s);
        TEST_MAIN_END()
    }
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    add_synthetic_import(s, u);
    add_synthetic_defs(s, u);

    f = fopen(sci1, "wb");
    CHECK(f != NULL);
    if (f) {
        CHECK_EQ_INT(sci_write(s, u, f), 0);
        CHECK_EQ_INT(fclose(f), 0);
    }
    text = fs_read_all(sci1, &n1);
    CHECK(text != NULL);
    if (!text) {
        sema_free(s);
        TEST_MAIN_END()
    }
    check_tags(text);

    /* write(read(write)) through the reader's preserved section spans. */
    sc = sci_read(s, sci1, text, n1);
    CHECK(sc != NULL);
    if (sc) {
        sb_init(&rw);
        sb_printf(&rw, "%s\n(build \"%s\")\n", SCI_VERSION_LINE, sc_compiler_build_id);
        for (i = 0; i < (int)sexp_section_count(sc->doc); i++)
            sexp_write_section(&rw, sexp_section_at(sc->doc, (size_t)i));
        CHECK_EQ_U64(sb_len(&rw), n1);
        CHECK(memcmp(sb_str(&rw), text, n1) == 0);
        sb_free(&rw);
    }

    /* A second write of the same unit must be byte-identical. */
    f = fopen(sci2, "wb");
    CHECK(f != NULL);
    if (f) {
        CHECK_EQ_INT(sci_write(s, u, f), 0);
        CHECK_EQ_INT(fclose(f), 0);
    }
    t2 = fs_read_all(sci2, &n2);
    CHECK(t2 != NULL);
    if (t2) {
        CHECK_EQ_U64(n2, n1);
        CHECK(n2 == n1 && memcmp(t2, text, n1) == 0);
        free(t2);
    }

    /* Registered and unregistered sections in one document. */
    sb_init(&rw);
    sb_putn(&rw, text, n1);
    CHECK_EQ_INT(x_write(s, u, &rw), 0);
    sb_putn(&rw, unknown, strlen(unknown));
    sb_putc(&rw, '\n');
    CHECK(spit(sci3, sb_str(&rw), sb_len(&rw)) == 0);

    x_seen = 0;    /* earlier round-trips also carry the registered section now */
    sc = sci_read(s, sci3, sb_str(&rw), sb_len(&rw));
    sb_free(&rw);
    CHECK(sc != NULL);
    CHECK(x_seen >= 1);    /* every read that sees @x-test dispatches to it */
    if (sc) {
        xs = sexp_section_find(sc->doc, "x-test");
        zs = sexp_section_find(sc->doc, "z-unknown");
        CHECK(xs != NULL);
        CHECK(zs != NULL);
        sb_init(&fw);
        CHECK_EQ_INT(x_write(s, u, &fw), 0);
        if (xs) {
            CHECK_EQ_U64(xs->rawlen, sb_len(&fw) - 1);
            CHECK(memcmp(xs->raw, sb_str(&fw), xs->rawlen) == 0);
        }
        if (zs) {
            CHECK_EQ_U64(zs->rawlen, strlen(unknown));
            CHECK(memcmp(zs->raw, unknown, zs->rawlen) == 0);
        }

        sb_init(&rw);
        sb_printf(&rw, "%s\n(build \"%s\")\n", SCI_VERSION_LINE, sc_compiler_build_id);
        for (i = 0; i < (int)sexp_section_count(sc->doc); i++) {
            const SexpSection *sec = sexp_section_at(sc->doc, (size_t)i);

            if (strcmp(sec->name, "x-test") == 0)
                CHECK_EQ_INT(x_write(s, u, &rw), 0);
            else
                sexp_write_section(&rw, sec);
        }
        {
            char *orig = fs_read_all(sci3, &n2);

            CHECK(orig != NULL);
            if (orig) {
                CHECK_EQ_U64(sb_len(&rw), n2);
                CHECK(memcmp(sb_str(&rw), orig, n2) == 0);
                free(orig);
            }
        }
        sb_free(&rw);
        sb_free(&fw);
    }

    /* A malformed document is an input error with a diagnostic. */
    CHECK(spit(bad, "(@unit\n  (unit \"x\"\n", strlen("(@unit\n  (unit \"x\"\n")) == 0);
    {
        Sema *bs = sema_new(NULL);

        CHECK(iface_load(bs, bad) == NULL);
        CHECK(diags_count(bs->diags, SEV_ERROR) >= 1);
        sema_free(bs);
    }

    free(text);
    sema_free(s);
    TEST_MAIN_END()
}
