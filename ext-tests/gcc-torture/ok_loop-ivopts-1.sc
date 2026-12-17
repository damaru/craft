// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-ivopts-1.c
// tags: portable c89
// c-note: foo is defined before main (the C prototype is dropped);
// c-note: the function-static t16/tmp arrays become ordinary locals in
// c-note: foo; the float * parameter is copied to a local and stored
// c-note: through inside unsafe.
fn foo(x: ptr f32) -> void {
    var xp: ptr f32 = x;
    var temp: f32 = 0.0;
    var t16: [16]f32 = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0];
    var tmp: [4]f32 = [0.0, ..];
    for (var i: i32 = 0; i < 4; i += 1) {
        var k: i32 = 3 - i;
        temp = t16[5 * k];
        for (var j: i32 = k + 1; j < 4; j += 1) {
            tmp[k] = t16[k + j * 4] * temp;
        }
    }
    unsafe {
        xp[0] = tmp[0];
        xp[1] = tmp[1];
        xp[2] = tmp[2];
        xp[3] = tmp[3];
    }
}
fn main() -> i32 {
    var x: [4]f32 = [0.0, ..];
    var xp: ptr f32 = null;
    unsafe {
        xp = (&x[0]) as ptr f32;
    }
    foo(xp);
    return 0;
}
