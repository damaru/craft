// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920612-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: -fwrapv case: ++j on INT_MAX wraps to INT_MIN in SafeC too, so
// c-note: (j > 0) is false as in C. ~0U is 0 - 1 in c_uint and the shift
// c-note: is logical on the unsigned value. ++j as a value is sequenced.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(var j: i32) -> i32 {
    j += 1;
    return (j > 0) as i32;
}
fn main() -> i32 {
    var umax: c_uint = 0 - 1;
    var shifted: c_uint = umax >> 1;
    if (f(shifted as i32) != 0) { abort(); }
    exit(0);
    return 0;
}
