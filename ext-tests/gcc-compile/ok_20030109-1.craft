// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030109-1.c
// tags: portable c89 needs-libc
// c-note: bar is an implicit declaration in C; it becomes an extern "C"
// c-note: fn returning i32 (its result is unused). Pointer differences
// c-note: go through usize casts (pointer subtraction is undefined).
extern "C" {
    fn bar(a: isize, b: isize) -> i32;
}
fn foo() -> void {
    var x1: i32 = 0;
    var x2: i32 = 0;
    var x3: i32 = 0;
    var d1: isize = 0;
    var d2: isize = 0;
    unsafe {
        d1 = (((&x2) as ptr i32) as usize - ((&x1) as ptr i32) as usize) as isize;
        d2 = (((&x3) as ptr i32) as usize - ((&x2) as ptr i32) as usize) as isize;
    }
    var r: i32 = bar(d1, d2);
}
