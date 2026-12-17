// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050502-2.c
// tags: portable c89 needs-libc
// c-note: the empty for loops are kept as while loops over a
// c-note: predeclared i (the C loops leave i usable afterwards);
// c-note: sizeof x becomes sizeof([11]c_char), the type spelling.
// c-note: Pointer indexing writes are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
fn foo(x: ptr c_char) -> void {
    var i: i32 = 0;
    while (i < 2) {
        i += 1;
    }
    unsafe {
        x[(i + i) as usize] = 0 as c_char;
    }
}
fn bar(x: ptr c_char) -> void {
    var i: i32 = 0;
    while (i < 2) {
        i += 1;
    }
    unsafe {
        x[(i + i + i + i) as usize] = 0 as c_char;
    }
}
fn main() -> i32 {
    var x: [11]c_char = ['I' as c_char, 'J' as c_char, 'K' as c_char, 'L' as c_char, 'M' as c_char, 'N' as c_char, 'O' as c_char, 'P' as c_char, 'Q' as c_char, 'R' as c_char, 0 as c_char];
    var exp1: [11]c_char = ['I' as c_char, 'J' as c_char, 'K' as c_char, 'L' as c_char, 0 as c_char, 'N' as c_char, 'O' as c_char, 'P' as c_char, 'Q' as c_char, 'R' as c_char, 0 as c_char];
    var exp2: [11]c_char = ['I' as c_char, 'J' as c_char, 'K' as c_char, 'L' as c_char, 'M' as c_char, 'N' as c_char, 'O' as c_char, 'P' as c_char, 0 as c_char, 'R' as c_char, 0 as c_char];
    foo((&x[0]) as ptr c_char);
    if (memcmp((&x[0]) as ptr const c_char, (&exp1[0]) as ptr const c_char, sizeof([11]c_char)) != 0) {
        abort();
    }
    x[4] = 'M' as c_char;
    bar((&x[0]) as ptr c_char);
    if (memcmp((&x[0]) as ptr const c_char, (&exp2[0]) as ptr const c_char, sizeof([11]c_char)) != 0) {
        abort();
    }
    return 0;
}
