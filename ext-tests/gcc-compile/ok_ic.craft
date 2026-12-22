// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ic.c
// tags: portable c89
// c-note: Indexing through ptr is inside unsafe; a is var
// c-note: because the body increments its parameter.

fn foo(ip: ptr i32, var a: i32) -> i32 {
    a += 1;
    var lt: bool = false;
    unsafe {
        lt = a < ip[a as usize];
    }
    if (lt) {
        return 1;
    }
    return 0;
}
