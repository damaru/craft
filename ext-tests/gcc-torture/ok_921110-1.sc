// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921110-1.c
// tags: portable c89 needs-libc
// c-note: typedef void (*frob)() becomes a SafeC function type alias,
// c-note: and the table initializer {abort} is kept at item level.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

type frob = () -> void;
var farr: [1]frob = [abort];
fn main() -> i32 {
    exit(0);
    return 0;
}
