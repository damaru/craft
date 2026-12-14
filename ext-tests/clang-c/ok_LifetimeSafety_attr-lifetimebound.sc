// source: refs/rust/src/llvm-project/clang/test/Sema/LifetimeSafety/attr-lifetimebound.c
// tags: sema c99
// review: ok
// c-note: upstream warns that f returns the address of the local i, because p
// is lifetimebound. SafeC has no lifetimebound attribute, so it is dropped.
// The pointer is never dereferenced, and the C emitter cannot lower ptr yet
// (E600-slice), so f takes and returns i32 to keep the same flow runnable. main
// is added for the run-mode area.
fn f(p: i32) -> i32 {
    return p;
}

fn g() -> i32 {
    var i: i32 = 0;
    return f(i);
}

fn main() -> i32 {
    return g();
}
