// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/rel.c
// tags: portable c89
fn foo(c: ptr i32, b: i32) -> i32 {
    var a: i32 = 0;
    unsafe {
        a = *c + b;
        c[1 as usize] = a;
    }
    return b;
}
