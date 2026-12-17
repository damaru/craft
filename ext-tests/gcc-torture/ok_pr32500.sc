// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr32500.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the noinline attributes are dropped; the global x is
// c-note: written inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var x: i32 = 0;
fn foo(i: i32) -> void {
    unsafe {
        x = i;
    }
}
fn bar() -> void {
    exit(0);
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var numbers: [4]i32 = [57005, 48879, 4919, 16930];
    for (var i: i32 = 1; i <= 12; i += 1) {
        if (i <= 4) {
            foo(numbers[(i - 1) as usize]);
        } else if (i >= 7 && i <= 9) {
            bar();
        }
    }
    abort();
    return 0;
}
