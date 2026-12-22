// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051104-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct is named S; the empty string literal becomes
// c-note: a one-element c_char array; global and pointer indexing work is
// c-note: inside unsafe.
struct S {
    len: i32,
    name: ptr c_char,
}
var empty: [1]c_char = [0];
var s: S = S { len: 0, name: null };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        s.name = (&empty[0]) as ptr c_char;
        if (s.name[s.len] != 0 as c_char) {
            s.name[s.len] = 0 as c_char;
        }
    }
    return 0;
}
