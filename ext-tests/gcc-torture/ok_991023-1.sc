// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991023-1.c
// tags: portable c89 needs-libc
// c-note: writes and reads of the top-level var global blah are inside
// c-note: unsafe (E401).
var blah: i32 = 0;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo() -> i32 {
    var r: i32 = 0;
    unsafe {
        for (var i: i32 = 0; i < 7; i += 1) {
            if (i == 7 - 1) {
                blah = 0xfcc;
            } else {
                blah = 0xfee;
            }
        }
        r = blah;
    }
    return r;
}
fn main() -> i32 {
    if (foo() != 0xfcc) {
        abort();
    }
    exit(0);
    return 0;
}
