// source: refs/rust/src/llvm-project/clang/test/Sema/suppress-deprecated.c
// tags: sema
// review: ok
// c-note: upstream runs with -Wno-deprecated-declarations and expects no
// diagnostics for calling a `__attribute__((deprecated))` extern function.
// SafeC has no deprecated attribute, so the call is kept against a local
// definition with the same name/shape (an extern "C" declaration would
// leave an undefined symbol at build). The C main already exists and is
// kept, with the argv pointer parameter dropped (null to a ptr param /
// local/global ptr do not lower; use integers).
fn OldFunction() -> i32 {
    return 0;
}

fn main() -> i32 {
    var r: i32 = OldFunction();
    return r;
}
