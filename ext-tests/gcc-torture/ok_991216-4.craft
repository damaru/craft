// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991216-4.c
// tags: portable c89 needs-libc
// c-note: static is dropped.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn bug(size: i32, tries: i32) -> void {
    var num: i32 = 0;
    while (num < size) {
        for (var i: i32 = 1; i < tries; i += 1) {
            num += 1;
        }
    }
}
fn main() -> i32 {
    bug(5, 10);
    exit(0);
    return 0;
}
