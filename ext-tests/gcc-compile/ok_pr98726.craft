// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98726.c
// tags: portable c89
// c-note: implicit int return type; the fall-off end returns 0.
// c-note: (short)a spells the cast through c_short; c converted to
// c-note: c_char for the b &= c compound assignment.
var a: i32 = 0;
var c: i32 = 0;
var b: c_char = 0;
fn d() -> i32 {
    unsafe {
        a = 0;
        while (a <= 21) {
            b = b & (c as c_char);
            a = ((a as c_short) as i32) + 1;
        }
    }
    return 0;
}
