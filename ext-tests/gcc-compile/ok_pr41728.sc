// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41728.c
// tags: portable c89
// c-note: reads of the var global array a are inside unsafe.
var a: [8]i32 = [0, ..];
fn s244() -> i32 {
    var lrc: i32 = 0;
    var j: i32 = 0;
    lrc = 0;
    for (j = 0; j < 7; j += 1) {
        var v1: i32 = 0;
        var v2: i32 = 0;
        unsafe {
            v1 = a[j as usize];
            v2 = a[(j + 1) as usize];
        }
        if (v1 != v2) {
            lrc = 1;
        }
    }
    if (lrc != 0) {
        return 0;
    }
    return 1;
}
