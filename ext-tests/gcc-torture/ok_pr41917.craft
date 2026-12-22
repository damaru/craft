// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41917.c
// tags: portable c89 needs-libc
// c-note: 0xc7d24b5e exceeds the i32 literal range (E313), so it is
// c-note: composed through a u32 const and cast to i32/c_uint;
// c-note: -2 on the unsigned global is (0 - 2) as c_uint. a is a
// c-note: var global read in unsafe. sizeof(i32) type-checks and is
// c-note: kept (no xfail: check passes).
extern "C" {
    fn abort() -> void;
}
var a_g: c_uint = 1;
fn main() -> i32 {
    const cv: u32 = 0xc7d24b5e;
    const ci: i32 = cv as i32;
    if (sizeof(i32) != (4 as usize)) {
        return 0;
    }
    if (ci > 0) {
        return 0;
    }
    var c: c_uint = cv as c_uint;
    var av: c_uint = 0;
    unsafe {
        av = a_g;
    }
    const neg2: c_uint = (0 - 2) as c_uint;
    var d: c_uint = av | neg2;
    var b: c_uint = 0;
    if (d == (0 as c_uint)) {
        b = c;
    } else {
        b = c % d;
    }
    if (b != c) {
        abort();
    }
    return 0;
}
