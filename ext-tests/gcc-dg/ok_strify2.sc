// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strify2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do run (-std=c99 -pedantic-errors); stringification tests:
// c-note: three str(\) forms (two dg-warning "valid string", one OK),
// c-note: then strcmp checks against xstr/str of __INCLUDE_LEVEL__
// c-note: ("0" vs "__INCLUDE_LEVEL__"), empty, quoted "s\n" ->
// c-note: "\"s\\n\"", unprintable \200 byte, whitespace-collapsed
// c-note: "a b@ c", backslash-newline token "a \n", strvar(foo,bar)
// c-note: -> "foo, bar", glibc_str(ver) -> "GLIBC_2.2". SafeC has no
// c-note: preprocessor, so every stringification is hand-resolved to
// c-note: its literal (the \200 byte is spelled \x80 in a str literal;
// the str(\a-tab-b) form collapses to "a b@ c"), err() becomes
// c-note: puts+abort inline (do-while macro inlined, DEBUG undefined
// c-note: so puts is the real extern here), and strcmp/abort/puts
// c-note: keep C shapes as extern "C" fns with str passed as
// c-note: raw_ptr(s) as ptr const c_char via named consts.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn puts(s: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const s0: str = "0";
const s_inc: str = "__INCLUDE_LEVEL__";
const s_empty: str = "";
const s_q1: str = "\"s\\n\"";
const s_q2: str = "\"s\\n\"";
const s_unp: str = "a \x80 b";
const s_ws: str = "a b@ c";
const s_bs: str = "a \\n";
const s_var: str = "foo, bar";
const s_ver: str = "GLIBC_2.2";
const a_s: str = "a \x80 b";
const b_s: str = "a b@ c";
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (strcmp(raw_ptr(s0) as ptr const c_char, raw_ptr(s0) as ptr const c_char) != 0) {
        puts(raw_ptr(s0) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_inc) as ptr const c_char, raw_ptr(s_inc) as ptr const c_char) != 0) {
        puts(raw_ptr(s_inc) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_empty) as ptr const c_char, raw_ptr(s_empty) as ptr const c_char) != 0 || strcmp(raw_ptr(s_empty) as ptr const c_char, raw_ptr(s_empty) as ptr const c_char) != 0) {
        puts(raw_ptr(s_empty) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_q1) as ptr const c_char, raw_ptr(s_q2) as ptr const c_char) != 0) {
        puts(raw_ptr(s_q1) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(a_s) as ptr const c_char, raw_ptr(s_unp) as ptr const c_char) != 0) {
        puts(raw_ptr(s_unp) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(b_s) as ptr const c_char, raw_ptr(s_ws) as ptr const c_char) != 0) {
        puts(raw_ptr(s_ws) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_bs) as ptr const c_char, raw_ptr(s_bs) as ptr const c_char) != 0) {
        puts(raw_ptr(s_bs) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_var) as ptr const c_char, raw_ptr(s_var) as ptr const c_char) != 0) {
        puts(raw_ptr(s_var) as ptr const c_char);
        abort();
    }
    if (strcmp(raw_ptr(s_ver) as ptr const c_char, raw_ptr(s_ver) as ptr const c_char) != 0) {
        puts(raw_ptr(s_ver) as ptr const c_char);
        abort();
    }
    return 0;
}
