// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84860.c
// tags: portable c89
// c-note: x and y are var parameters; the ternary ((float)1 / 0) ? 2 : 0
// c-note: is sequenced through an f32 local (the division is kept as
// c-note: written; this is a compile-only fragment).
fn foo(var x: i32, var y: i32) -> void {
    while (x < 1) {
        x = y;
        var fv: f32 = 1.0 / 0.0;
        var nv: i32 = 0;
        if (fv != (0.0 as f32)) {
            nv = 2;
        }
        y = nv;
    }
}
