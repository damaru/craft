// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20061101-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn tar(i: i32) -> i32 {
    if (i != 36863) {
        abort();
    }
    return -1;
}
fn bug(q: i32, bcount: i32) -> void {
    var j: i32 = 0;
    var outgo: i32 = 0;
    while (j != -1) {
        outgo += 1;
        if (outgo > q - 1) {
            outgo = q - 1;
        }
        j = tar(outgo * bcount);
    }
}
fn main() -> i32 {
    bug(5, 36863);
    return 0;
}
