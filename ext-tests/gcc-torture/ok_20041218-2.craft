// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041218-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the VLA struct s { char b[n] } is concretised to the sole
// c-note: call size n = 123 as struct S123 with [123]c_char; the packed
// c-note: attribute is dropped (a char array keeps its size); n++ still
// c-note: runs before sizeof, as in C. test is reserved, hence test_fn.
extern "C" {
    fn abort() -> void;
}
struct S123 { b: [123]c_char }
fn test_fn(var n: i32) -> usize {
    n += 1;
    return sizeof(S123);
}
fn main() -> i32 {
    if ((test_fn(123) as i32) != 123) {
        abort();
    }
    return 0;
}
