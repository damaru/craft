// source: refs/rust/src/llvm-project/clang/test/Sema/main-no-return-c89-2.c
// tags: sema c89
// review: fixed `if (true)` -> `if (1 == 1)`, matching the C `if (1)` and avoiding the bare-`true` emit (ISS-183)
// c-note: expected-no-diagnostics upstream: in C89 a main that falls off the
// end after a call to exit is fine (exit is noreturn). SafeC's exit comes from
// the C99 prelude via cinclude and returns `diverges`, so main needs no return
// after it; the trailing `return 0` keeps main total on the path the checker
// cannot prove dead.
use stdlib = cinclude("stdlib.h");

fn main() -> i32 { unsafe {
    if (1 == 1) {
        stdlib.exit(1);
    }
    return 0;
} }
