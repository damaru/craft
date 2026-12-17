// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pass.c
// tags: portable c89 gcc-ext
// c-note: K&R definitions normalised (all parameters and both
// c-note: returns are implicit int). bar calls the three-parameter
// c-note: foo with six arguments in C; the extra arguments (e, q
// c-note: and (int) &w) are dropped because SafeC function arity
// c-note: is strict and they are side-effect free (foo sums its
// c-note: first three arguments). The (int) &q cast goes through
// c-note: ptr void and usize inside unsafe. The dg
// c-note: untyped_assembly requirement is dropped (no asm in the
// c-note: body).
fn foo(a: i32, b: i32, c: i32) -> i32 {
    return a + b + c;
}
fn bar() -> i32 {
    var q: i32 = 0;
    var w: i32 = 0;
    var e: i32 = 0;
    var r: i32 = 0;
    var t: i32 = 0;
    var y: i32 = 0;
    var qa: i32 = 0;
    unsafe {
        qa = (((&q) as ptr void) as usize) as i32;
    }
    return foo(qa, q, w);
}
