// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3478.c
// tags: conformance c23 c2y
// review: ok
// c-note: upstream is a single expected-error for an unterminated /*
// comment at end of file (partial preprocessing token/comment at EOF
// was UB, now diagnosed). There is no well-formed program to keep: the
// ok_ file is the empty shape the C file reduces to once the trailing
// partial comment is removed, namely just the RUN/header comment that
// preceded it. main is added because the run-mode contract needs one
// (the C file has no code at all) and returns 0; the unterminated-
// comment diagnostic itself has no SafeC equivalent and is recorded
// here rather than reproduced.
fn main() -> i32 {
    return 0;
}
