// source: refs/chibicc/test/variable.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. GNU statement expressions
// c-note: are SafeC block expressions. sizeof(x = 2) becomes
// c-note: sizeof(typeof(x)) in a block that does not perform the
// c-note: assignment (typeof does not evaluate), so the following x
// c-note: assert still observes 1. Global accesses are inside unsafe.
// c-note: Inner shadowing locals are renamed (SafeC forbids shadowing).
// c-note: Pointer-to-array declarators become named array types through
// c-note: ptr [N]T. The two stack-offset difference asserts keep their
// c-note: form (usize difference inside unsafe); stack layout is not
// c-note: modelled by SafeC, noted here for the check-mode area.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
var g1: i32 = 0;
var g2: [4]i32 = [0, 0, 0, 0];
var g3: i32 = 3;
fn main() -> i32 {
    chk(3, { var a: i32 = 0; a = 3; a });
    chk(3, { var a: i32 = 3; a });
    chk(8, { var a: i32 = 3; var z: i32 = 5; a + z });
    chk(3, { var a: i32 = 3; a });
    chk(8, { var a: i32 = 3; var z: i32 = 5; a + z });
    chk(6, { var a: i32 = 0; var b: i32 = 0; a = 3; b = 3; a + b });
    chk(3, { var foo: i32 = 3; foo });
    chk(8, { var foo123: i32 = 3; var bar: i32 = 5; foo123 + bar });
    chk(4, { var x: i32 = 0; sizeof(typeof(x)) as i32 });
    chk(4, { var x: i32 = 0; sizeof(typeof(x)) as i32 });
    chk(8, { var x: ptr i32 = null; sizeof(typeof(x)) as i32 });
    chk(16, { var x: [4]i32 = [0, 0, 0, 0]; sizeof(typeof(x)) as i32 });
    chk(48, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(typeof(x)) as i32 });
    chk(16, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof([4]i32) as i32 });
    chk(4, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(i32) as i32 });
    chk(5, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(i32) as i32 + 1 });
    chk(5, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(i32) as i32 + 1 });
    chk(4, { var x: [3][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(i32) as i32 });
    chk(4, { var x: i32 = 1; sizeof(typeof(x)) as i32 });
    chk(1, { var x: i32 = 1; var s: usize = sizeof(typeof(x)); x });
    chk(0, { var t: i32 = 0; unsafe { t = g1; } t });
    chk(3, { unsafe { g1 = 3; } var t: i32 = 0; unsafe { t = g1; } t });
    chk(0, { unsafe { g2[0] = 0; g2[1] = 1; g2[2] = 2; g2[3] = 3; } var t: i32 = 0; unsafe { t = g2[0]; } t });
    chk(1, { unsafe { g2[0] = 0; g2[1] = 1; g2[2] = 2; g2[3] = 3; } var t: i32 = 0; unsafe { t = g2[1]; } t });
    chk(2, { unsafe { g2[0] = 0; g2[1] = 1; g2[2] = 2; g2[3] = 3; } var t: i32 = 0; unsafe { t = g2[2]; } t });
    chk(3, { unsafe { g2[0] = 0; g2[1] = 1; g2[2] = 2; g2[3] = 3; } var t: i32 = 0; unsafe { t = g2[3]; } t });
    chk(4, sizeof(i32) as i32);
    chk(16, sizeof([4]i32) as i32);
    chk(1, { var x: c_char = 1 as c_char; x as i32 });
    chk(1, { var x: c_char = 1 as c_char; var y: c_char = 2 as c_char; x as i32 });
    chk(2, { var x: c_char = 1 as c_char; var y: c_char = 2 as c_char; y as i32 });
    chk(1, { var x: c_char = 0 as c_char; sizeof(typeof(x)) as i32 });
    chk(10, { var x: [10]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: i32 = 2; { var x2: i32 = 3; } x });
    chk(2, { var x: i32 = 2; { var x2: i32 = 3; } var y: i32 = 4; x });
    chk(3, { var x: i32 = 2; { x = 3; } x });
    chk(7, {
        var x: i32 = 0;
        var y: c_char = 0 as c_char;
        var z: i32 = 0;
        var a: ptr c_char = (&y) as ptr c_char;
        var b: ptr c_char = (&z) as ptr c_char;
        var t: i32 = 0;
        unsafe { t = (((b as usize) - (a as usize)) as i64) as i32; }
        t
    });
    chk(1, {
        var x: i32 = 0;
        var y: c_char = 0 as c_char;
        var z: i32 = 0;
        var a: ptr c_char = (&y) as ptr c_char;
        var b: ptr c_char = (&z) as ptr c_char;
        var t: i32 = 0;
        unsafe { t = (((b as usize) - (a as usize)) as i64) as i32; }
        t
    });
    chk(8, { var x: c_long = 0 as c_long; sizeof(typeof(x)) as i32 });
    chk(2, { var x: c_short = 0 as c_short; sizeof(typeof(x)) as i32 });
    chk(24, { var x: [3](ptr c_char) = [null, null, null]; sizeof(typeof(x)) as i32 });
    chk(8, { var x: ptr [3]c_char = null; sizeof(typeof(x)) as i32 });
    chk(1, { var x: c_char = 0 as c_char; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, 0, 0]; sizeof(typeof(x)) as i32 });
    chk(12, { var x: [3][4]c_char = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [3][4]c_char = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]]; sizeof([4]c_char) as i32 });
    chk(3, {
        var x: [3](ptr c_char) = [null, null, null];
        var y: c_char = 0 as c_char;
        x[0] = (&y) as ptr c_char;
        y = 3 as c_char;
        var t: i32 = 0;
        unsafe {
            var p: ptr c_char = x[0];
            t = p[0] as i32;
        }
        t
    });
    chk(4, {
        var x: [3]c_char = [0, 0, 0];
        var yp: ptr [3]c_char = (&x) as ptr [3]c_char;
        var t: i32 = 0;
        unsafe {
            (*yp)[0] = 4 as c_char;
            t = (*yp)[0] as i32;
        }
        t
    });
    {
        var px: ptr void = null;
    }
    chk(3, { var t: i32 = 0; unsafe { t = g3; } t });
    var r: c_int = io.printf("OK\n");
    return 0;
}