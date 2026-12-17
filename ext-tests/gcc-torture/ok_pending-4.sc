// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pending-4.c
// tags: portable c89 needs-libc
// c-note: K&R parameter declarations are normalized to typed SafeC
// c-note: params; main's unused argc/argv are dropped. The
// c-note: uninitialized A1 is initialized to 0 (only its address
// c-note: is passed to the empty dummy).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn dummy(x: ptr i32, y: i32) -> void {
}
fn main() -> i32 {
    var cols: i32 = 9;
    var cnt0: i32 = 0;
    var cnt1: i32 = 0;
    var a1: i32 = 0;
    for (var i: i32 = cols - 1; i != 0; i -= 1) {
        if (i == 1) {
            dummy((&a1) as ptr i32, i);
            cnt0 += 1;
        } else {
            dummy((&a1) as ptr i32, i - 1);
            cnt1 += 1;
        }
    }
    if (cnt0 != 1 || cnt1 != 7) {
        abort();
    }
    exit(0);
    return 0;
}
