// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr64067.c
// tags: portable c89
// c-note: A file-scope compound literal cannot form a pointer in a global
// c-note: initializer, so the struct becomes a defined var temp and the var
// c-note: table entry is filled inside foo in unsafe.
struct S {
    s: i32
}
var tmp_s: S = S { s: 42 };
var v: [1]ptr i32 = [null];
fn foo() -> ptr i32 {
    var r: ptr i32 = null;
    unsafe {
        v[0] = (&tmp_s.s) as ptr i32;
        r = v[0];
    }
    return r;
}
