// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/builtin-nan-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_nan is rewritten as the libm nan() function with the
// c-note: same payload strings; the file-scope doubles are assigned in
// c-note: main inside unsafe and compared with memcmp as in C.

extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
    fn nan(s: ptr const c_char) -> f64;
}
var n1: f64 = 0.0;
var n2: f64 = 0.0;
fn main() -> i32 {
    var s1: [4]c_char = ['0' as c_char, 'x' as c_char, '1' as c_char, 0];
    var s2: [4]c_char = ['0' as c_char, 'X' as c_char, '1' as c_char, 0];
    unsafe {
        n1 = nan((&s1[0]) as ptr const c_char);
        n2 = nan((&s2[0]) as ptr const c_char);
        if (memcmp((&n1) as ptr const void, (&n2) as ptr const void, sizeof(f64)) != 0) {
            abort();
        }
    }
    return 0;
}
