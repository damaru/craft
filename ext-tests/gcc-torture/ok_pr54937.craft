// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr54937.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped. globals a
// c-note: and terminate_me are renamed ga/terminate_me_g; accesses
// c-note: are inside unsafe and the function pointer is copied to a
// c-note: local before the call.
var ga: [1]i32 = [0];
var terminate_me_g: (c_int) -> void = null;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn t(c: i32) -> void {
    for (var i: i32 = 0; i < c; i += 1) {
        if (i != 0) {
            var tm: (c_int) -> void = null;
            unsafe {
                tm = terminate_me_g;
            }
            tm(0);
        }
        unsafe {
            ga[i as usize] = 0;
        }
    }
}
fn main() -> i32 {
    unsafe {
        terminate_me_g = exit;
    }
    t(100);
    abort();
    return 0;
}
