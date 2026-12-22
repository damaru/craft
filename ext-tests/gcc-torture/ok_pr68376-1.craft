// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68376-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 1;
var d: c_schar = 0;
fn main() -> i32 {
    unsafe {
        while (a < 1) {
            while (b < 1) {
                var e: c_schar = ((~(d as i32)) as c_schar);
                if ((d as i32) < 1) {
                    e = d;
                }
                d = e;
                if (c == 0) {
                    abort();
                }
                b += 1;
            }
            a += 1;
        }
        if ((d as i32) != 0) {
            abort();
        }
        return 0;
    }
}
