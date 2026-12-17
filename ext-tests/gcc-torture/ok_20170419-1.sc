// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20170419-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #define INT_MAX/INT_MIN become const i32 items (INT_MIN folded
// c-note: as -2147483647 - 1); volatile dropped; ((a == 0) != (b - INT_MIN))
// c-note: is sequenced through two bool locals; var global x is in unsafe;
// c-note: __builtin_abort becomes abort().
const INT_MAX: i32 = 0x7fffffff;
const INT_MIN: i32 = -2147483647 - 1;
var x: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: i32 = 0;
    var b: i32 = -INT_MAX;
    for (var j: i32 = 0; j < 18; j += 1) {
        var lhs: bool = a == 0;
        var rhs: bool = (b - INT_MIN) != 0;
        unsafe {
            x = (lhs != rhs) as i32;
        }
    }
    unsafe {
        if (x != 0) {
            abort();
        }
    }
    return 0;
}
