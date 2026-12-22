// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/opout.c
// tags: portable c89
// c-note: the empty implicit-int x and y become void functions.
// c-note: z's (int) casts of &a, &b and of the function values x
// c-note: and z go through ptr void and usize inside unsafe
// c-note: (casting a function value directly is E314).
fn x() -> void {
}
fn y() -> void {
}
fn z(a: i32, b: i32) -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    var xv: i32 = 0;
    var zv: i32 = 0;
    unsafe {
        av = (((&a) as ptr void) as usize) as i32;
        bv = (((&b) as ptr void) as usize) as i32;
        xv = (((&x) as ptr void) as usize) as i32;
        zv = (((&z) as ptr void) as usize) as i32;
    }
    return av + bv + xv + zv;
}
