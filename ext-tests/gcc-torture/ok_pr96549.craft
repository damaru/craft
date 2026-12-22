// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr96549.c
// tags: portable c89 needs-libc gcc-ext
// c-note: (c ^= (b = 1L)) is sequenced (b is assigned 1 first), and
// c-note: the (short) cast is explicit. Global accesses are in unsafe.
var c_g: c_long = (0 as c_long) - (1 as c_long);
var b_g: c_long = 0 as c_long;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        b_g = 1 as c_long;
        c_g = c_g ^ (1 as c_long);
    }
    var cv: c_long = 0 as c_long;
    unsafe {
        cv = c_g;
    }
    var sv: c_short = (cv * (3 as c_long)) as c_short;
    if ((3 as c_long) > (sv as c_long)) {
        return 0;
    }
    abort();
    return 1;
}
