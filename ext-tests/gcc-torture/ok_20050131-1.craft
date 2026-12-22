// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050131-1.c
// tags: portable c89 needs-libc
// c-note: a++ as a value is sequenced explicitly (compute 0 % a, then
// c-note: increment); the unused result x is consumed by _u. foo's
// c-note: parameter a is a var parameter as it is incremented.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(var a: i32) -> i32 {
    var x: i32 = 0 % a;
    a += 1;
    var _u: i32 = x;
    return a;
}
fn main() -> i32 {
    if (foo(9) != 10) {
        abort();
    }
    exit(0);
    return 0;
}
