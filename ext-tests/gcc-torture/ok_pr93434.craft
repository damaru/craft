// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93434.c
// tags: portable c89 needs-libc
// c-note: #define N expands to the literal 16 for the array length;
// c-note: !i in the test becomes (1.0 if i == 0 else 0.0) compared
// c-note: against the double fields; the second loop counter is
// c-note: named i2 (a second var i in main would be E201).
extern "C" {
    fn abort() -> void;
}
struct creal_T { re: f64, im: f64 }
fn main() -> i32 {
    var t2: [16]creal_T = [creal_T { re: 0.0, im: 0.0 }, ..];
    var inval: f64 = 1.0;
    for (var j: i32 = 0; j < 16; j += 1) {
        t2[j].re = 0.0;
        t2[j].im = 0.0;
    }
    for (var j2: i32 = 0; j2 < 4; j2 += 1) {
        var i: i32 = j2 * 4;
        t2[i].re = inval;
        t2[i].im = inval;
        var k: i32 = i + 3;
        t2[k].re = inval;
        t2[k].im = inval;
        t2[i] = t2[k];
        t2[k].re = inval;
    }
    for (var i2: i32 = 0; i2 < 2; i2 += 1) {
        var want: f64 = if (i2 == 0) { 1.0 } else { 0.0 };
        if (t2[i2].re != want || t2[i2].im != want) {
            abort();
        }
    }
    return 0;
}
