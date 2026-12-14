// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-clang-section-macho.c
// tags: sema
// review: fixed E401: the never-written global `a` became `const`
// c-note: upstream is `#pragma clang section` lines for a Mach-O target
// (empty section names, one valid `__TEXT,__text`, and two invalid names
// expected to error: a missing segment comma and an over-long section
// name) plus `int a;`. SafeC has no section pragmas, so all pragmas are
// dropped and only `int a;` is kept, as `const a: i32 = 0;` (read-only,
// never written); an ok_ test
// cannot keep the expected errors. main is added for the run-mode area.
const a: i32 = 0;

fn main() -> i32 {
    return a;
}
