// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113114.c
// tags: portable c89
var val: [128]f32 = [0.0, ..];
var x: f32 = 0.0;
fn bar() -> void {
    var i: i32 = 55;
    while (i >= 0) {
        unsafe {
            x += val[(i as usize)];
        }
        i -= 1;
    }
}
