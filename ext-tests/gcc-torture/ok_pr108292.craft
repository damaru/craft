// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr108292.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the GCC vector_size(64) unsigned typedef V (16 lanes)
// c-note: is rewritten as the scalar array [16]c_uint;
// c-note: __builtin_sub_overflow(0, 6, &x[5]) becomes the scalar
// c-note: wrapping subtraction into lane 5; the vector shift
// c-note: x >>= ((V){} != x) & 31 shifts only lane 5 (by 31) and
// c-note: the other lanes by 0. The sizeof/char-bit guard is
// c-note: dropped (4-byte unsigned, 8-bit char on this target).
var x_arr: [16]c_uint = [0, ..];
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        x_arr[5] = (0 as c_uint) - (6 as c_uint);
        if (x_arr[5] != (0 as c_uint)) {
            x_arr[5] = x_arr[5] >> 31;
        }
    }
    for (var i: i32 = 0; i < 16; i += 1) {
        var xv: c_uint = 0 as c_uint;
        unsafe {
            xv = x_arr[i];
        }
        var expv: c_uint = if (i == 5) { 1 as c_uint } else { 0 as c_uint };
        if (xv != expv) {
            abort();
        }
    }
    return 0;
}
