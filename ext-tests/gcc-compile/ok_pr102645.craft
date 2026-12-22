// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr102645.c
// tags: portable c99
// c-note: volatile is dropped. The outer for over the global c is a
// c-note: while loop that reloads c in unsafe and stores cv + 1 in
// c-note: place of the C continue; declarations inside the for
// c-note: headers are C99.
var a: [1]i32 = [0];
var d: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn main() -> i32 {
    var bv: i32 = 0;
    var cv0: i32 = 0;
    unsafe {
        bv = b;
        cv0 = c;
    }
    if ((bv != 0) && (cv0 != 0)) {
        while (true) {
            var cv: i32 = 0;
            unsafe {
                cv = c;
            }
            if (!(cv < 3)) {
                break;
            }
            for (var e: i32 = 0; e < 6; e += 1) {
                for (var f: i32 = 0; f < 12; f += 1) {
                    var dv: i32 = 0;
                    var av: i32 = 0;
                    unsafe {
                        dv = d;
                        av = a[0];
                    }
                    var t: bool = (dv != 0) && (av != 0);
                    if (t) {
                    }
                }
            }
            unsafe {
                c = cv + 1;
            }
        }
    }
    return 0;
}
