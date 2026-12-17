// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56448.c
// tags: portable c89
// c-note: volatile on a is dropped. The local c array is filled
// c-note: inside unsafe each iteration because its &b and &a[0]
// c-note: elements refer to var globals; only the elements the C
// c-note: initialiser sets to non-null are written.
var a: [1]i32 = [0];
var b: i32 = 0;
fn foo() -> void {
    while (true) {
        var c: [3][6]ptr i32 = [[null, null, null, null, null, null], [null, null, null, null, null, null], [null, null, null, null, null, null]];
        unsafe {
            c[0][3] = (&b) as ptr i32;
            c[1][2] = (&b) as ptr i32;
            c[2][4] = (&b) as ptr i32;
            c[2][5] = (&a[0]) as ptr i32;
            b = *c[2][5];
        }
    }
}
