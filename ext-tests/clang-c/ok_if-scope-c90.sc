// source: refs/rust/src/llvm-project/clang/test/Parser/if-scope-c90.c
// tags: parser c90
// review: fixed added main; c-note records the sizeof emitter gap (ISS-192)
// c-note: expected-no-diagnostics upstream. Under C90, an enum declared in the
// controlling expression of an `if` is visible for the whole if statement, so
// `return a` sees a = 0 and `return b` sees b = 1. SafeC has no enum declaration
// inside an if condition, no local enum (E399) and sizeof takes a type, so the
// enum is item level with the same values and sizeof(enum) is sizeof(i32).
// sizeof of a type does not lower (E600-slice; inside `>` it is reported as
// HX_BINARY, ISS-192), so the emit step fails while `safec check` passes.
enum AB { a, b }

fn f(z: i32) -> i32 {
    if (z > (sizeof(i32) as i32)) {
        return AB.a as i32;
    }
    return AB.b as i32;
}

fn main() -> i32 {
    if (f(0) != AB.b as i32) { return 1; }
    if (f(5) != AB.a as i32) { return 1; }
    return 0;
}
