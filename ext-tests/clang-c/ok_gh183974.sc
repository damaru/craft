// source: refs/rust/src/llvm-project/clang/test/Sema/gh183974.c
// tags: sema blocks
// review: fixed read-only global x is const (E401)
// c-note: upstream (-fblocks -verify) is one expected-error line:
// `__block int x;` ("'__block' is not allowed on a nonlocal variable")
// followed by a plain `int x;`. SafeC has no __block storage and the
// ok_ file must be well formed, so the error form is dropped and the
// plain definition is kept as the global x (zero-initialised, as SafeC
// needs a value). Added main for run mode (upstream has none).
const x: i32 = 0;

fn main() -> i32 {
    return x - x;
}
