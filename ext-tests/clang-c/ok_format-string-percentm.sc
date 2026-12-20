// source: refs/rust/src/llvm-project/clang/test/Sema/format-string-percentm.c
// tags: sema
// review: fixed added the missing `main` (the file did not link)
// c-note: expected-no-diagnostics upstream (PR 4142: the glibc %m printf
// extension must not warn). SafeC gets printf from the C99 prelude via
// cinclude, which keeps the real glibc declaration, so the format check is the
// C library's.
use io = cinclude("stdio.h");

fn percentm() -> void { unsafe {
    io.printf("%m");
} }

// upstream is -fsyntax-only and has no main.
fn main() -> i32 {
    percentm();
    return 0;
}
