// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64006.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_mul_overflow is rewritten with a wrapping
// c-note: product and a division-back check in c_longlong (the
// c-note: concrete factors are positive); function test is renamed
// c-note: test_fn (test is reserved); global v is renamed gv and
// c-note: accessed in unsafe; the sizeof(long) branch is resolved
// c-note: to the 64-bit case (v == 1); noinline/noclone dropped;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var gv: i32 = 0;
fn test_fn(x: ptr c_long, y: i32) -> c_long {
    var xp: ptr c_long = x;
    var s: c_longlong = 1 as c_longlong;
    for (var idx: i32 = 0; idx < y; idx += 1) {
        var xv: c_longlong = 0 as c_longlong;
        unsafe {
            xv = (xp[idx as usize] as c_longlong);
        }
        var prod: c_longlong = s * xv;
        var ov: bool = false;
        if ((xv != (0 as c_longlong))) {
            ov = ((prod / xv) != s);
        }
        if (ov) {
            unsafe {
                gv += 1;
            }
        } else {
            s = prod;
        }
    }
    return s as c_long;
}
fn main() -> i32 {
    var darr: [7]c_long = [975 as c_long, 975 as c_long, 975 as c_long, 975 as c_long, 975 as c_long, 975 as c_long, 975 as c_long];
    var r: c_long = test_fn((&darr[0]) as ptr c_long, 7);
    unsafe {
        if (gv != 1) {
            abort();
        }
    }
    return 0;
}
