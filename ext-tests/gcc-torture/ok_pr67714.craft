// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr67714.c
// tags: portable c99 needs-libc gcc-ext
// c-note: globals b/c are renamed gb/gc_ and accessed in unsafe;
// c-note: volatile on g is dropped; the for loop over global c
// c-note: becomes a while loop; the for loop variable in fn1 is
// c-note: renamed ii; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var gb: c_uint = 0 as c_uint;
var gc_: i32 = 0;
fn fn1() -> c_schar {
    var d: c_schar = 0 as c_schar;
    for (var ii: i32 = 0; ii < 1; ii += 1) {
        d = -15 as c_schar;
    }
    return d;
}
fn main() -> i32 {
    unsafe {
        gc_ = 0;
        while (gc_ < 1) {
            gb = 0 as c_uint;
            gc_ += 1;
        }
    }
    var e: c_char = fn1() as c_char;
    var bv: c_uint = 0 as c_uint;
    unsafe {
        bv = gb;
    }
    var f: c_schar = (((e as i32) ^ (bv as i32)) as c_schar);
    var gv1: i32 = f as i32;
    if (gv1 != -15) {
        abort();
    }
    return 0;
}
