// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090711-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline dropped. long long maps to c_longlong. fn div
// c-note: renamed divfn (div is a prelude/libc name).
extern "C" {
    fn abort() -> void;
}
fn divfn(val: c_longlong) -> c_longlong {
    return val / (32768 as c_longlong);
}
fn main() -> i32 {
    var d1: c_longlong = 0 as c_longlong - 990000000 as c_longlong;
    var d2: c_longlong = divfn(d1);
    if (d2 != 0 as c_longlong - 30212 as c_longlong) {
        abort();
    }
    return 0;
}
