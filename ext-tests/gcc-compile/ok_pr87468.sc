// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr87468.c
// tags: portable c89
// c-note: the Duff-style switch (case 1 falls through an if into cases
// c-note: 2 and 3) is flattened to match arms: case 1 calls f only when
// c-note: d is nonzero, cases 2..=3 call f directly. e() && !0 is the
// c-note: i32 value of (e() != 0).
var a: i32 = 0;
extern "C" {
    fn e() -> i32;
    fn f() -> void;
}
fn b() -> void {
    var c: i32 = 1;
    while (c <= 3) {
        var d: i32 = 0;
        if (e() != 0) {
            d = 1;
        }
        match c {
            1 => {
                if (d != 0) {
                    f();
                }
            }
            2..=3 => {
                f();
            }
            default => {
            }
        }
        unsafe {
            if (a != 0) {
                c += 1;
            }
        }
    }
}
