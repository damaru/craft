// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051021-1.c
// tags: portable c89 needs-libc
// c-note: global count accesses are inside unsafe; the bitwise & operands
// c-note: are sequenced into locals so both calls still execute.
var count: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo1() -> i32 {
    unsafe {
        count += 1;
    }
    return 0;
}
fn foo2() -> i32 {
    unsafe {
        count += 1;
    }
    return 0;
}
fn main() -> i32 {
    var a: bool = foo1() == 1;
    var b: bool = foo2() == 1;
    if (a && b) {
        abort();
    }
    unsafe {
        if (count != 2) {
            abort();
        }
    }
    return 0;
}
