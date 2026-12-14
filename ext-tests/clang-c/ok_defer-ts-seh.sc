// source: refs/rust/src/llvm-project/clang/test/Sema/defer-ts-seh.c
// tags: sema defer-ts
// review: ok
// c-note: upstream expects one error: `__leave` inside a `_Defer` body
// nested in MS SEH `__try/__finally` on Windows. Neither _Defer nor SEH
// __try/__finally/__leave exists in SafeC (no defer construct; the file
// would not lower), so the illegal __leave is dropped and the
// well-formed shape kept: f becomes a loop whose body models the
// finally block executing on leave (i increments once, then breaks).
// The second __try with a nested __try inside _Defer is legal upstream
// and likewise folds to a plain increment. main added; C has none.
fn f() -> i32 {
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < 1) {
        n += 1;
        break;
    }
    n += 1;
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 2) { bad += 1; }
    return bad;
}
