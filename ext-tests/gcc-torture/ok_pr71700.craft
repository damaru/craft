// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71700.c
// tags: portable c89 needs-libc
// c-note: the signed 16-bit and unsigned 1-bit bit-fields are
// c-note: plain i32/c_uint fields (values -1 and 0 fit the
// c-note: declared widths, layout is not observed).
extern "C" {
    fn abort() -> void;
}
struct S { f0: i32, f1: c_uint }
var b: i32 = 0;
var c: [2]S = [S { f0: 0 - 1, f1: 0 }, S { f0: 0 - 1, f1: 0 }];
var d: S = S { f0: 0, f1: 0 };
fn main() -> i32 {
    unsafe {
        var e: S = c[0];
        d = e;
        if (d.f1 != 0) {
            abort();
        }
        return 0;
    }
}
