// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG22.c
// tags: portable c89
// c-note: the ternary becomes if/else through the mag local; the
// c-note: other operand 0 is 0.0 as f32.
fn Rotate(angle: f32) -> void {
    var mag: f32 = 0.0 as f32;
    if (angle < (0.0 as f32)) {
        mag = 0.0 as f32 - angle;
    } else {
        mag = angle;
    }
}
