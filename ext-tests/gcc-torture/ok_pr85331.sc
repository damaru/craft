// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85331.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the double64plus target guard is resolved true; the
// c-note: vector_size double/long long typedefs become [2]f64 and
// c-note: the __builtin_shuffle(y, m) mask {10000000001, 0} (indices
// c-note: taken modulo 2) is written out as the swap r = {y[1], y[0]}.
extern "C" {
    fn abort() -> void;
}
fn foo(r: ptr f64) -> void {
    var yv: [2]f64 = [1.0, 2.0];
    var rp: ptr f64 = r;
    unsafe {
        rp[0] = yv[1];
        rp[1] = yv[0];
    }
}
fn main() -> i32 {
    var r: [2]f64 = [0.0, 0.0];
    foo((&r[0]) as ptr f64);
    if (r[0] != 2.0 || r[1] != 1.0) {
        abort();
    }
    return 0;
}
