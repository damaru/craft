// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990604-1.c
// tags: portable c89 needs-libc
// c-note: global b accesses are in unsafe; the do-while becomes a
// c-note: while(true) loop with the exit test sequenced at the end.
var b: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn f() -> void {
    var i: i32 = 0;
    var bval: i32 = 0;
    unsafe {
        bval = b;
    }
    if (bval == 0) {
        while (true) {
            unsafe {
                b = i;
            }
            i += 1;
            if (!(i < 10)) {
                break;
            }
        }
    }
}
fn main() -> i32 {
    var bval: i32 = 0;
    f();
    unsafe {
        bval = b;
    }
    if (bval != 9) {
        abort();
    }
    return 0;
}
