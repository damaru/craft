// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-attr.c
// tags: sema c2x
// review: ok
// c-note: upstream is a one-liner: `[[]] void func();` with a
// pre-C23-incompatibility warning (and a C2X-extension warning under C17).
// SafeC has no [[]] attribute lists, so the attribute is dropped and func
// becomes a plain empty (void) -> void function, which is the well-formed
// shape the warning is about. main is added (C test is syntax-only, no
// main) and calls func, which is an empty no-op returning nothing.
fn func() -> void {
}

fn main() -> i32 {
    func();
    return 0;
}
