// source: refs/rust/src/llvm-project/clang/test/Parser/block-block-storageclass.c
// tags: parser blocks
// review: ok
// c-note: expected-no-diagnostics upstream. `__block` marks a variable
// captured by a block; SafeC has no blocks, so the storage class is dropped
// and the two locals are ordinary mutable locals. `const char *message` is a
// str, `X` an i32, and main returns X as in C.
use io = cinclude("stdio.h");

fn _Block_byref_release(src: ptr void) -> void {
}

fn main() -> i32 { unsafe {
    var X: i32 = 1234;
    var message: str = "HELLO";

    X = X - 1234;

    X += 1;

    io.printf("%s(%d)\n", message, X);
    X -= 1;

    return X;
} }
