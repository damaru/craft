// source: refs/chibicc/test/constexpr.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Constant-expression array
// c-note: lengths are folded by hand to the literal length each C constant
// c-note: expression evaluates to (including pointer-arithmetic lengths
// c-note: scaled by the pointee size), and the arrays are declared with
// c-note: that length so sizeof still checks the folded value. The local
// c-note: enum becomes the file-scope enum Ten. The switch statement
// c-note: expression becomes a match. The g41 initializer selects its
// c-note: else branch by hand (0.0 is false) with the comma expression
// c-note: sequenced; its value is 11.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
enum Ten { ten = 10 }
var g40: f32 = 1.5 as f32;
var g41: f64 = if (0.0 != 0.0) { 55.0 } else { 1.0 + (((1.0 * 5.0) / 2.0) * (2 as f64) * (2.0 as f64)) };
fn main() -> i32 {
    chk(10, Ten.ten as i32);
    chk(1, {
        var i: i32 = 0;
        match 3 {
            3 => { i += 1; }
            default => { }
        }
        i
    });
    chk(8, { var x: [2]i32 = [0, 0]; sizeof(typeof(x)) as i32 });
    chk(6, { var x: [6]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(6, { var x: [6]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(7, { var x: [7]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(6, { var x: [6]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: [2]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(15, { var x: [15]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(271, { var x: [271]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(8, { var x: [8]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(12, { var x: [12]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(3, { var x: [3]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(255, { var x: [255]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(32847, { var x: [32847]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, { var x: [1]c_char = [0, ..]; sizeof(typeof(x)) as i32 });
    chk(1, {
        var t: i32 = 0;
        unsafe { t = ((g40 == (1.5 as f32)) as i32); }
        t
    });
    chk(1, {
        var t: i32 = 0;
        unsafe { t = ((g41 == (11 as f64)) as i32); }
        t
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}