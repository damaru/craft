// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78559.c
// tags: portable c89 needs-libc
// c-note: goto lbl_2582 (back to the if) is rewritten as a loop with
// c-note: continue; the ternary in fn2 becomes if/else returning c_short;
// c-note: global accesses are in unsafe.
var g: i32 = 20;
var d: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn fn2(p1: i32, p2: i32) -> c_short {
    if ((p2 >= 2) || ((5 >> p2) != 0)) {
        return p1 as c_short;
    } else {
        return (p1 << p2) as c_short;
    }
}
fn main() -> i32 {
    var result: i32 = 0;
    unsafe {
        while (true) {
            if (g != 0) {
                var c1: i32 = -3;
                while (c1 != 0) {
                    result = fn2(1, g) as i32;
                    c1 += 1;
                }
            } else {
                var i1: i32 = 0;
                while (i1 < 2) {
                    if (d != 0) {
                        continue;
                    }
                    i1 += 2;
                }
            }
            break;
        }
        if (result != 1) {
            abort();
        }
    }
    return 0;
}
