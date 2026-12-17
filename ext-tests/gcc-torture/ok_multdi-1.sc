// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/multdi-1.c
// tags: portable c89 needs-libc
// c-note: -1 as c_longlong is written 0 - 1 in that type (large literals
// c-note: are rejected); the file-scope var is accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
var mpy_res: c_longlong = 0 as c_longlong;
fn mpy(a: c_long, b: c_long) -> c_ulonglong {
    return (a as c_ulonglong) * (b as c_ulonglong);
}
fn main() -> i32 {
    unsafe {
        mpy_res = (mpy(1 as c_long, (0 as c_long - 1 as c_long))) as c_longlong;
        if (mpy_res != ((0 as c_longlong) - (1 as c_longlong))) {
            abort();
        }
    }
    return 0;
}
