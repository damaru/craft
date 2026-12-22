#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/sexp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SexpNode *read_src(SexpDoc **docp, Diags **dp, SrcMap **mp,
                          const char *src) {
    size_t len = strlen(src);
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "t.crafti", src, len);
    Diags *d = diags_new(m);
    SexpDoc *doc = sexp_doc_new();
    SexpNode *root = sexp_read(doc, d, f, src, len);

    *docp = doc;
    *dp = d;
    *mp = m;
    return root;
}

static void close_src(SexpDoc *doc, Diags *d, SrcMap *m) {
    sexp_doc_free(doc);
    diags_free(d);
    srcmap_free(m);
}

static void check_node(const SexpNode *n, const char *want) {
    Sb b;

    sb_init(&b);
    sexp_write_canonical(&b, n);
    CHECK_EQ_STR(sb_str(&b), want);
    sb_free(&b);
}

static char *write_doc(const SexpNode *root) {
    Sb b;
    char *out;
    const SexpNode *k;

    sb_init(&b);
    for (k = sexp_head(root); k; k = sexp_next(k))
        sexp_write_canonical(&b, k);
    out = malloc(sb_len(&b) + 1);
    memcpy(out, sb_str(&b), sb_len(&b) + 1);
    sb_free(&b);
    return out;
}

static void check_canon(const char *src, const char *want) {
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, src);
    char *out;

    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    out = write_doc(root);
    if (strcmp(out, want) != 0)
        fprintf(stderr, "canonical: got [%s] want [%s]\n", out, want);
    CHECK_EQ_STR(out, want);
    free(out);
    close_src(doc, d, m);
}

static char *render_diags(Diags *d) {
    char *buf = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&buf, &n);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

static void expect_err(const char *src, const char *want) {
    size_t len = strlen(src);
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "t.crafti", src, len);
    Diags *d = diags_new(m);
    SexpDoc *doc = sexp_doc_new();
    SexpNode *root = sexp_read(doc, d, f, src, len);
    char *out;

    CHECK(root == NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    out = render_diags(d);
    if (strstr(out, want) == NULL)
        fprintf(stderr, "diag: want [%s] got:\n%s", want, out);
    CHECK(strstr(out, want) != NULL);
    free(out);
    close_src(doc, d, m);
}

static void test_canonical(void) {
    check_canon("", "");
    check_canon("   \t\r\n  ", "");
    check_canon("; only a comment", "");
    check_canon("()", "()");
    check_canon("( )", "()");
    check_canon("((()))", "((()))");
    check_canon("(a   b\t(c)\n d)", "(a b (c) d)");
    check_canon("  (a\n  b  )  ", "(a b)");
    check_canon("(a;comment\n b)", "(a b)");
    check_canon("(a;delimits\nb)", "(a b)");
    check_canon("(a @b)", "(a @b)");
    check_canon("(@)", "(@)");

    check_node(NULL, "()");

    {
        SexpNode none = {0};

        check_node(&none, "()");
    }
}

static void test_roundtrip(void) {
    const char *src =
        "(root (a 1) (b \"str\") (c (d e)) (f \"x y\") empty-list ())";
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, src);
    char *first = write_doc(root);
    SexpDoc *doc2;
    Diags *d2;
    SrcMap *m2;
    SexpNode *root2 = read_src(&doc2, &d2, &m2, first);
    char *second;

    CHECK(root2 != NULL);
    CHECK_EQ_INT(diags_count(d2, SEV_ERROR), 0);
    second = write_doc(root2);
    CHECK_EQ_STR(first, second);
    free(first);
    free(second);
    close_src(doc2, d2, m2);
    close_src(doc, d, m);
}

static void test_escapes(void) {
    const char *src =
        "\"a\\\\b\\\"c\\nd\\re\\tf\\0g\\x41\\x7f\\x01h\"";
    static const char want_bytes[] = {
        'a', '\\', 'b', '"', 'c', '\n', 'd', '\r', 'e', '\t',
        'f', '\0', 'g', 'A', 0x7f, 0x01, 'h'
    };
    const char *want_out =
        "\"a\\\\b\\\"c\\nd\\re\\tf\\0gA\\x7f\\x01h\"";
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, src);
    SexpNode *s;
    const char *data;
    size_t len;
    char *out;

    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    CHECK_EQ_INT(sexp_child_count(root), 1);
    s = sexp_child(root, 0);
    CHECK(sexp_kind(s) == SEXP_STRING);
    data = sexp_str_data(s, &len);
    CHECK_EQ_INT(len, sizeof want_bytes);
    CHECK(memcmp(data, want_bytes, sizeof want_bytes) == 0);
    out = write_doc(root);
    CHECK_EQ_STR(out, want_out);
    free(out);

    check_canon("\"\\x00\"", "\"\\0\"");
    check_canon("\"\\x1f\"", "\"\\x1f\"");
    check_canon("\"\\x7f\"", "\"\\x7f\"");
    check_canon("\"\\\\\"", "\"\\\\\"");
    check_canon("\"\\\"\"", "\"\\\"\"");
    check_canon("\"\\n\\r\\t\\0\"", "\"\\n\\r\\t\\0\"");
    close_src(doc, d, m);
}

static void test_utf8(void) {
    const char *src = "(h\xc3\xa9llo (\"\xe2\x98\x83\" \xc3\xa9))";
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, src);
    SexpNode *form;
    SexpNode *atom;
    SexpNode *str;
    SexpNode *inner;
    const char *p;
    size_t len;
    char *out;

    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    form = sexp_child(root, 0);
    atom = sexp_child(form, 0);
    CHECK(sexp_is_atom(atom, "h\xc3\xa9llo"));
    p = sexp_atom_text(atom, &len);
    CHECK_EQ_INT(len, 6);
    CHECK(memcmp(p, "h\xc3\xa9llo", 6) == 0);

    inner = sexp_child(form, 1);
    str = sexp_child(inner, 0);
    CHECK(sexp_kind(str) == SEXP_STRING);
    p = sexp_str_data(str, &len);
    CHECK_EQ_INT(len, 3);
    CHECK(memcmp(p, "\xe2\x98\x83", 3) == 0);

    out = write_doc(root);
    CHECK_EQ_STR(out, src);
    free(out);

    check_canon("(\xc3\xa9)", "(\xc3\xa9)");
    close_src(doc, d, m);
}

static void test_errors(void) {
    expect_err(")", "t.crafti:1:1: error: E114: unexpected ')'\n");
    expect_err("(a))", "t.crafti:1:4: error: E114: unexpected ')'\n");
    expect_err("(a", "t.crafti:1:1: error: E114: unterminated list\n");
    expect_err("(", "t.crafti:1:1: error: E114: unterminated list\n");
    expect_err("\"abc", "t.crafti:1:1: error: E114: unterminated string\n");
    expect_err("\"a\nb\"", "t.crafti:1:1: error: E114: unterminated string\n");
    expect_err("\"a\\q\"",
               "t.crafti:1:3: error: E114: invalid escape '\\q' in string\n");
    expect_err("\"\\xzz\"",
               "t.crafti:1:2: error: E114: invalid \\x escape in string\n");
    expect_err("\"\\x4\"",
               "t.crafti:1:2: error: E114: invalid \\x escape in string\n");
    expect_err("\"\\x0\"",
               "t.crafti:1:2: error: E114: invalid \\x escape in string\n");
}

static void test_depth(void) {
    char deep[301];
    char ok[600];
    size_t i;
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root;

    for (i = 0; i < 300; i++)
        deep[i] = '(';
    deep[300] = '\0';
    expect_err(deep,
               "t.crafti:1:257: error: E114: s-expression nested too deeply\n");

    for (i = 0; i < 256; i++)
        ok[i] = '(';
    ok[256] = 'x';
    for (i = 0; i < 256; i++)
        ok[257 + i] = ')';
    ok[513] = '\0';
    root = read_src(&doc, &d, &m, ok);
    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    CHECK_EQ_INT(sexp_child_count(root), 1);
    close_src(doc, d, m);
}

static void test_sections(void) {
    const char *src =
        "  ; leading comment\n"
        "(@version 1)\n"
        "\n"
        "(@funcs\n"
        "  ; inner\n"
        "  (f 1)\n"
        "  (g 2))\n"
        "(@empty)\n"
        "(plain 3)\n";
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, src);
    const SexpSection *v;
    const SexpSection *fn;
    const SexpSection *e;
    const char *fp;
    Sb b;

    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    CHECK_EQ_INT(sexp_child_count(root), 4);
    CHECK_EQ_INT(sexp_section_count(doc), 3);

    v = sexp_section_at(doc, 0);
    CHECK(v != NULL);
    CHECK_EQ_STR(v->name, "version");
    CHECK(v->form == sexp_child(root, 0));
    CHECK(v->raw == strstr(src, "(@version 1)"));
    CHECK_EQ_INT(v->rawlen, strlen("(@version 1)"));

    fn = sexp_section_find(doc, "funcs");
    CHECK(fn != NULL);
    CHECK_EQ_STR(fn->name, "funcs");
    CHECK(fn->form == sexp_child(root, 1));
    fp = strstr(src, "(@funcs");
    CHECK(fn->raw == fp);
    CHECK_EQ_INT(fn->rawlen,
                 strlen("(@funcs\n  ; inner\n  (f 1)\n  (g 2))"));

    e = sexp_section_at(doc, 2);
    CHECK(e != NULL);
    CHECK_EQ_STR(e->name, "empty");
    CHECK_EQ_INT(e->rawlen, strlen("(@empty)"));

    CHECK(sexp_section_at(doc, 3) == NULL);
    CHECK(sexp_section_find(doc, "plain") == NULL);
    CHECK(sexp_section_find(doc, "nope") == NULL);

    sb_init(&b);
    sexp_write_section(&b, v);
    CHECK_EQ_STR(sb_str(&b), "(@version 1)\n");
    sb_clear(&b);
    sexp_write_section(&b, fn);
    CHECK_EQ_STR(sb_str(&b), "(@funcs\n  ; inner\n  (f 1)\n  (g 2))\n");
    sb_clear(&b);
    sexp_write_section(&b, e);
    CHECK_EQ_STR(sb_str(&b), "(@empty)\n");
    sb_clear(&b);
    sexp_write_section(&b, NULL);
    CHECK_EQ_STR(sb_str(&b), "");
    sb_clear(&b);
    sexp_write(&b, sexp_child(root, 1));
    CHECK_EQ_STR(sb_str(&b), "(@funcs\n  (f 1)\n  (g 2)\n)");
    sb_clear(&b);
    sexp_write(&b, sexp_child(root, 3));
    CHECK_EQ_STR(sb_str(&b), "(plain 3)");
    sb_free(&b);

    close_src(doc, d, m);
}

static void test_sections_extra(void) {
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root;
    SexpSection s;
    SexpNode *kids[2];
    SexpNode *form;
    Arena *a;
    Sb b;
    const char *dup = "(@x 1)(@x 2)";

    root = read_src(&doc, &d, &m, dup);
    CHECK(root != NULL);
    CHECK_EQ_INT(sexp_section_count(doc), 2);
    CHECK_EQ_INT(sexp_section_find(doc, "x")->rawlen, strlen("(@x 1)"));
    CHECK(sexp_section_at(doc, 1)->raw == strstr(dup, "(@x 2)"));
    close_src(doc, d, m);

    check_canon("(a (@inner 1))", "(a (@inner 1))");
    check_canon("(a\n;c\n@b)", "(a @b)");

    root = read_src(&doc, &d, &m, "(a (@inner 1))");
    CHECK_EQ_INT(sexp_section_count(doc), 0);
    close_src(doc, d, m);

    a = arena_new();
    kids[0] = sexp_make_atom(a, "@syn");
    kids[1] = sexp_make_atom(a, "7");
    form = sexp_make_list(a, kids, 2);
    s.name = "syn";
    s.form = form;
    s.raw = NULL;
    s.rawlen = 0;
    sb_init(&b);
    sexp_write_section(&b, &s);
    CHECK_EQ_STR(sb_str(&b), "(@syn\n  7\n)\n");
    sb_free(&b);
    arena_free(a);
}

static void test_comments(void) {
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m,
                               "; one\n(a ; two\n b) ; three\n(c)\n;eof");
    char *out;

    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    CHECK_EQ_INT(sexp_child_count(root), 2);
    out = write_doc(root);
    CHECK_EQ_STR(out, "(a b)(c)");
    CHECK(strchr(out, ';') == NULL);
    free(out);
    close_src(doc, d, m);

    check_canon("(a;tail\n)", "(a)");
    check_canon("(;c\n)", "()");
    check_canon("\"a;b\"", "\"a;b\"");
}

static void test_spans(void) {
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, "  (a b)");
    SexpNode *form;

    CHECK(root != NULL);
    CHECK_EQ_INT(root->off, 0);
    CHECK_EQ_INT(root->end, 7);
    form = sexp_child(root, 0);
    CHECK_EQ_INT(form->off, 2);
    CHECK_EQ_INT(form->end, 7);
    CHECK_EQ_INT(sexp_child(form, 0)->off, 3);
    CHECK_EQ_INT(sexp_child(form, 0)->end, 4);
    CHECK_EQ_INT(sexp_child(form, 1)->off, 5);
    CHECK_EQ_INT(sexp_child(form, 1)->end, 6);
    close_src(doc, d, m);
}

static void test_builders(void) {
    Arena *a = arena_new();
    SexpNode *x = sexp_make_atom(a, "foo");
    SexpNode *s = sexp_make_string(a, "a\0b", 3);
    SexpNode *k[3];
    SexpNode *l;
    SexpNode *empty;
    const char *p;
    size_t n;
    uint64_t v;

    CHECK(sexp_kind(x) == SEXP_ATOM);
    p = sexp_atom_text(x, &n);
    CHECK_EQ_STR(p, "foo");
    CHECK_EQ_INT(n, 3);
    CHECK(sexp_is_atom(x, "foo"));
    CHECK(!sexp_is_atom(x, "fo"));
    CHECK(sexp_atom_text(x, NULL) != NULL);

    CHECK(sexp_kind(s) == SEXP_STRING);
    p = sexp_str_data(s, &n);
    CHECK_EQ_INT(n, 3);
    CHECK(memcmp(p, "a\0b", 3) == 0);
    CHECK(sexp_atom_text(s, NULL) == NULL);
    CHECK(sexp_str_data(x, NULL) == NULL);

    k[0] = sexp_make_atom(a, "a");
    k[1] = sexp_make_atom(a, "b");
    k[2] = sexp_make_string(a, "c", 1);
    l = sexp_make_list(a, k, 3);
    CHECK(sexp_kind(l) == SEXP_LIST);
    CHECK_EQ_INT(sexp_child_count(l), 3);
    CHECK(sexp_head(l) == k[0]);
    CHECK(sexp_next(k[0]) == k[1]);
    CHECK(sexp_next(k[1]) == k[2]);
    CHECK(sexp_next(k[2]) == NULL);
    CHECK(sexp_child(l, 1) == k[1]);
    CHECK(sexp_child(l, 3) == NULL);
    CHECK_EQ_STR(sexp_atom_text(sexp_child(l, 0), NULL), "a");
    CHECK(sexp_child(l, 99) == NULL);

    empty = sexp_make_list(a, NULL, 0);
    CHECK(sexp_head(empty) == NULL);
    CHECK_EQ_INT(sexp_child_count(empty), 0);
    CHECK(sexp_child(empty, 0) == NULL);

    check_node(l, "(a b \"c\")");
    check_node(empty, "()");

    CHECK(sexp_u64(sexp_make_atom(a, "42"), &v));
    CHECK_EQ_U64(v, 42);
    CHECK(sexp_u64(sexp_make_atom(a, "0"), &v));
    CHECK_EQ_U64(v, 0);
    CHECK(sexp_u64(sexp_make_atom(a, "0xff"), &v));
    CHECK_EQ_U64(v, 255);
    CHECK(sexp_u64(sexp_make_atom(a, "0X10"), &v));
    CHECK_EQ_U64(v, 16);
    CHECK(sexp_u64(sexp_make_atom(a, "18446744073709551615"), &v));
    CHECK_EQ_U64(v, 18446744073709551615ULL);
    CHECK(!sexp_u64(sexp_make_atom(a, "-1"), &v));
    CHECK(!sexp_u64(sexp_make_atom(a, "+1"), &v));
    CHECK(!sexp_u64(sexp_make_atom(a, "12x"), &v));
    CHECK(!sexp_u64(sexp_make_atom(a, "1ff"), &v));
    CHECK(!sexp_u64(sexp_make_atom(a, "0x"), &v));
    CHECK(!sexp_u64(s, &v));
    CHECK(!sexp_u64(NULL, &v));

    arena_free(a);
}

static void test_null_accessors(void) {
    SexpNode atom = {0};

    atom.kind = SEXP_ATOM;
    CHECK(sexp_kind(NULL) == SEXP_NONE);
    CHECK(sexp_next(NULL) == NULL);
    CHECK(sexp_head(NULL) == NULL);
    CHECK(sexp_head(&atom) == NULL);
    CHECK_EQ_INT(sexp_child_count(NULL), 0);
    CHECK_EQ_INT(sexp_child_count(&atom), 0);
    CHECK(sexp_child(NULL, 0) == NULL);
    CHECK(sexp_child(&atom, 0) == NULL);
    CHECK(sexp_atom_text(NULL, NULL) == NULL);
    CHECK(sexp_str_data(NULL, NULL) == NULL);
    CHECK(!sexp_is_atom(NULL, "x"));
    CHECK(sexp_section_count(NULL) == 0);
    CHECK(sexp_section_at(NULL, 0) == NULL);
    CHECK(sexp_section_find(NULL, "x") == NULL);
}

static void test_doc_arena(void) {
    Arena *a = arena_new();
    SexpDoc *doc = sexp_doc_new_in(a);
    SrcMap *m = srcmap_new();
    FileId f;
    Diags *d;
    SexpNode *root;
    unsigned char *p;

    f = srcmap_add(m, "t.crafti", "(x)", 3);
    d = diags_new(m);
    root = sexp_read(doc, d, f, "(x)", 3);
    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    sexp_doc_free(doc);
    p = arena_alloc(a, 8);
    CHECK(p != NULL);
    arena_free(a);
    diags_free(d);
    srcmap_free(m);
    sexp_doc_free(NULL);
}

static void test_writer_section_single(void) {
    SexpDoc *doc;
    Diags *d;
    SrcMap *m;
    SexpNode *root = read_src(&doc, &d, &m, "(@only)");
    Sb b;

    CHECK(root != NULL);
    CHECK_EQ_INT(sexp_section_count(doc), 1);
    CHECK_EQ_STR(sexp_section_at(doc, 0)->name, "only");
    sb_init(&b);
    sexp_write(&b, sexp_child(root, 0));
    CHECK_EQ_STR(sb_str(&b), "(@only)");
    sb_free(&b);
    close_src(doc, d, m);
}

int main(void) {
    test_canonical();
    test_roundtrip();
    test_escapes();
    test_utf8();
    test_errors();
    test_depth();
    test_sections();
    test_sections_extra();
    test_comments();
    test_spans();
    test_builders();
    test_null_accessors();
    test_doc_arena();
    test_writer_section_single();
    TEST_MAIN_END()
}
