// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/920810-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The K&R normalize is normalized to a typed parameter (declared var
// c-note: because C assigns to it). __builtin_strcmp becomes strcmp from
// c-note: cinclude string.h, and sprintf comes from cinclude stdio.h; the
// c-note: format and expected strings are named arrays.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn normalize(var x: f64) -> f64 {
    if (x == 0.0) {
        x = 0.0;
    }
    return x;
}
fn main() -> i32 {
    var b: [9]c_char = [0, ..];
    var fmt: [3]c_char = ['%' as c_char, 'g' as c_char, 0];
    var zero_s: [2]c_char = ['0' as c_char, 0];
    unsafe {
        io.sprintf((&b[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, normalize(-0.0));
    }
    var sc: c_int = 0;
    unsafe {
        sc = cs.strcmp((&b[0]) as ptr const c_char, (&zero_s[0]) as ptr const c_char);
    }
    if (sc != 0) {
        abort();
    }
    exit(0);
    return 0;
}
