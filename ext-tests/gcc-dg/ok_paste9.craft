// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste9.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do run; #include <string.h> hand-resolved (strchr only).
// c-note: S(str,args...) is "  " str "\n", ##args; with an empty
// c-note: variadic argument the ## deletes the comma, so S("foo")
// c-note: is the string literal "  foo\n", written out directly.
// c-note: abort and strchr are hand externs; '\n' is passed as 10.
extern "C" {
    fn abort() -> void;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}
fn main() -> i32 {
    const s: str = "  foo\n";
    var p: ptr c_char = strchr(raw_ptr(s) as ptr const c_char, 10);
    if (p == null) {
        abort();
    }
    return 0;
}
