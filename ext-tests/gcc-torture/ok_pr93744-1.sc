// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93744-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: (a > 0) * (b |= 2) is sequenced: the assignment side effect
// c-note: happens even though a > 0 is false, so b |= 2 is unconditional.
type I = i32;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: i32 = 0;
    var b: I = 0;
    var gt: i32 = 0;
    if (a > 0) {
        gt = 1;
    }
    b = b | 2;
    if (b != 2) {
        abort();
    }
    return 0;
}
