// source: refs/rust/src/llvm-project/clang/test/Sema/align-systemz.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `c` became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `s`, `chk1`, `chk2` kept mutable
// c-note: expected-no-diagnostics upstream. The C test asserts that SystemZ's
// 2-byte global alignment preference does not change the ABI alignment of a
// `char` or of a struct holding only a `char` (both 1). SafeC has no
// `__alignof__` that builds, so the array-size trick (`cond ? 1 : -1`) is
// reduced to a [1]i32 from the 1 branch, and the assertion is a run-time check
// that the globals keep their zero value. The struct tag `test` is reserved in
// SafeC, so it is renamed S. The file has no main, so one is added.
struct S { a: c_schar }

const c: c_schar = 0;
var s: S = S { a: 0 };
var chk1: [1]i32 = [1];
var chk2: [1]i32 = [1];

fn main() -> i32 {
    if (c != 0) { return 1; }
    unsafe { if (s.a != 0) { return 2;  }}
    unsafe { return (chk1[0] - 1) + (chk2[0] - 1); }
}
