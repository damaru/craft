// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030821-1.c
// tags: portable c89 needs-libc
// c-note: 0x80ffffff and 0x8000fffe exceed the i32 literal range (E313),
// c-note: so they are written as bitwise complements of in-range literals
// c-note: (same 32-bit patterns); x & mask / comparison use explicit i32.
extern "C" {
    fn abort() diverges;
}
fn foo(x: i32) -> i32 {
    var m: i32 = ~(0x7f000000 as i32);
    var t: i32 = ~(0x7fff0001 as i32);
    if ((x & m) != t) {
        abort();
    }
    return 0;
}
fn main() -> i32 {
    return foo(~(0x7fff0001 as i32));
}
