// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47155.c
// tags: portable c89 needs-libc gcc-ext
// c-note: b and c are never written after their initializers and
// c-note: stay const-safe reads; only a is a var global, written
// c-note: inside unsafe; __builtin_abort becomes abort; the
// c-note: (unsigned char) conversion is an explicit as cast.
const b: c_schar = (-127) as c_schar;
const c: i32 = 1;
var a: c_uint = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var rhs: c_uchar = (((0 - 6) * c) as c_uchar);
    var cond: bool = (b as i32) <= (rhs as i32);
    unsafe {
        if (cond) {
            a = 1;
        } else {
            a = 0;
        }
        if (a == (0 as c_uint)) {
            abort();
        }
    }
    return 0;
}
