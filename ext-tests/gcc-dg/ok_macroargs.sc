// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/macroargs.c
// tags: portable needs-cpp
// c-note: dg-do run, traditional cpp; hand-expanded to the exact expected
// c-note: strings the C test compares: f(foo ,bar) and f(<newline>foo,bar)
// c-note: both give " foo  bar". g("1<newline>, 2") gives "1 , 2" (newline
// c-note: becomes a space). testquoting expectations taken from its strcmp
// c-note: literals verbatim.
extern "C" {
    fn abort() -> void;
    fn strcmp(s1: ptr const c_char, s2: ptr const c_char) -> c_int;
}
fn testquoting() -> void {
    const str1: str = "\"a\"  \"\\\"a\\\"\"";
    const str2: str = " \t  \" \\t\"";
    const e1: str = "\"a\"  \"\\\"a\\\"\"";
    const e2: str = " \t  \" \\t\"";
    if (strcmp(raw_ptr(str1) as ptr const c_char, raw_ptr(e1) as ptr const c_char) != 0) {
        abort();
    }
    if (strcmp(raw_ptr(str2) as ptr const c_char, raw_ptr(e2) as ptr const c_char) != 0) {
        abort();
    }
}
fn main() -> i32 {
    const str1: str = " foo  bar";
    const str2: str = " foo  bar";
    const g1: str = "1 , 2";
    const e_g: str = "1 , 2";
    if (strcmp(raw_ptr(str1) as ptr const c_char, raw_ptr(str2) as ptr const c_char) != 0) {
        abort();
    }
    if (strcmp(raw_ptr(g1) as ptr const c_char, raw_ptr(e_g) as ptr const c_char) != 0) {
        abort();
    }
    testquoting();
    return 0;
}
