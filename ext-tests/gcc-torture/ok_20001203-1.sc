// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001203-1.c
// tags: portable c89 needs-libc
// c-note: anonymous struct becomes item-level struct X. The local x is
// c-note: initialised with a struct literal b: [0]; tmp zero-initialised.
struct X {
    a: c_long,
    b: [1]c_char,
}
extern "C" {
    fn exit(code: i32) -> void;
}
fn foo() -> void {
    var x: X = X { a: 2, b: [0] };
}
fn main() -> i32 {
    var tmp: i32 = 0;
    foo();
    tmp = 1;
    exit(0);
    return 0;
}
