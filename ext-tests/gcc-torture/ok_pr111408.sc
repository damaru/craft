// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111408.c
// tags: portable c89 needs-libc
// c-note: all accesses to the var globals are inside unsafe (whole bodies);
// c-note: sizeof(int) is written as sizeof(i32) = 4, so the modulus is 32.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gc: i32 = 0;
var gd: i32 = 0;
var ge: c_short = 0;
fn foo() -> i32 {
    unsafe {
        var cv: i32 = ga % 32;
        gc = cv;
        if ((gb & ((1 as i32) << cv)) != 0) {
            return 0 - 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        while (ge != (1 as c_short)) {
            var gv: i32 = foo();
            if ((gv + gd - 9 + gd) != 0) {
                ge = ((ge as i32) + 1) as c_short;
                continue;
            }
            while (true) {
                abort();
            }
        }
    }
    return 0;
}
