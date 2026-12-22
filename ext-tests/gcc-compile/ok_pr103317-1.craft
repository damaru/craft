// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr103317-1.c
// tags: portable c89
// c-note: 16 - 11 is folded to 5; char comparisons widen with as.
var a: i32 = 0;
var b: i32 = 0;
var c: c_char = 0;
fn d() -> void {
    var cv: c_char = 0;
    var bv: i32 = 0;
    unsafe {
        cv = c;
        bv = b;
    }
    var e: c_char = cv;
    if (bv != 0) {
        if ((cv as i32) < 5) {
            e = (5 as c_char);
        }
    }
    if ((e as i32) > 8) {
        e = (8 as c_char);
    }
    unsafe {
        a = e as i32;
    }
}
