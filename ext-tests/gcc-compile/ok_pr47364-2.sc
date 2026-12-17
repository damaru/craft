// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47364-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: __SIZE_TYPE__ is spelled usize; strlen and foo are
// c-note: extern "C" declarations.
extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
    fn foo(a: ptr c_char, b: ptr const c_char) -> void;
}
fn bar(prefix: ptr const c_char) -> i32 {
    var buff: [256]c_char = [0, ..];
    foo((&buff[0]) as ptr c_char, prefix);
    var ln: usize = strlen((&buff[0]) as ptr const c_char);
    return ln as i32;
}
