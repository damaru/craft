// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040706-1.c
// tags: portable c89 needs-libc
// c-note: i is declared outside the loop as in C so the post-loop test
// c-note: still sees i == 10; the increment is sequenced before continue.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var i: i32 = 0;
    while (i < 10) {
        i += 1;
        continue;
    }
    if (i < 10) {
        abort();
    }
    exit(0);
    return 0;
}
