// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041113-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no va_list/va_arg, so test is concretised to its sole
// c-note: call site: four trailing i32 parameters checked in order, as in
// c-note: the corpus va_arg rewrites. test is a reserved name, hence
// c-note: args_check. The global a is read inside unsafe in main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var ga: f64 = 40.0;
fn args_check(x: i32, v1: i32, v2: i32, v3: i32, v4: i32) -> void {
    if (v1 != 1) {
        abort();
    }
    if (v2 != 2) {
        abort();
    }
    if (v3 != 3) {
        abort();
    }
    if (v4 != 4) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var q: i32 = (ga / 10.0) as i32;
        args_check(0, 1, 2, 3, q);
    }
    exit(0);
    return 0;
}
