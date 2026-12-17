// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050206-1.c
// tags: portable c89
// c-note: the out-of-bounds writes u[1] and u[2] on a [1] array are
// c-note: kept as written (compile-only test; SafeC traps at run
// c-note: time, but this suite only checks).
fn foo() -> c_ushort {
    var u: [1]c_ushort = [1];
    u[0 as usize] = 0;
    u[1 as usize] = 1;
    u[2 as usize] = 2;
    return (u[0 as usize] + u[1 as usize] + u[2 as usize]) as c_ushort;
}
