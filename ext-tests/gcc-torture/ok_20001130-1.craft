// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001130-1.c
// tags: portable c99 needs-libc
// c-note: static mem becomes a file-scope var array. The post-increment index
// c-note: x++ is sequenced as idx = x; x += 1 before the recursive call, and
// c-note: the mem store is inside unsafe. inline is dropped.
var mem: [3]i32 = [0, 0, 0];
extern "C" {
    fn abort() -> void;
}
fn bar() -> i32 {
    return 1;
}
fn foo(var x: i32) -> i32 {
    if (x != 0) {
        return x;
    }
    var idx: i32 = x;
    x += 1;
    unsafe {
        mem[idx] = foo(bar());
    }
    if (x != 1) {
        abort();
    }
    return 0;
}
fn main() -> i32 {
    foo(0);
    return 0;
}
