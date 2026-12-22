// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-14.c
// tags: portable c89 needs-libc
// c-note: for (i = 3; --i;) is sequenced as decrement-then-test in a
// c-note: while loop; the int * parameter is copied to a local pointer
// c-note: and stored through inside unsafe; the global array element
// c-note: pointer is built in main inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a3: [3]i32 = [0, ..];
fn f(a: ptr i32) -> void {
    var ap: ptr i32 = a;
    var i: i32 = 3;
    while (true) {
        i -= 1;
        if (i == 0) {
            break;
        }
        unsafe {
            ap[i] = 42 / i;
        }
    }
}
fn main() -> i32 {
    var ap: ptr i32 = null;
    unsafe {
        ap = (&a3[0]) as ptr i32;
    }
    f(ap);
    var v1: i32 = 0;
    var v2: i32 = 0;
    unsafe {
        v1 = a3[1];
        v2 = a3[2];
    }
    if (v1 != 42 || v2 != 21) {
        abort();
    }
    exit(0);
    return 0;
}
