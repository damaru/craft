// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960419-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SIZE becomes a const; int a[SIZE] = {1} becomes [1, ..]
// c-note: (zero-filled remainder).
const SIZE: usize = 8;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: [SIZE]i32 = [1, ..];
    for (var i: usize = 0; i < SIZE; i += 1) {
        if (a[i] != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
