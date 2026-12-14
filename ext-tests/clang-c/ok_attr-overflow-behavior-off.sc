// source: refs/rust/src/llvm-project/clang/test/Sema/attr-overflow-behavior-off.c
// tags: sema
// review: ok
// c-note: the whole C file is one line: an overflow_behavior(wrap) typedef
// that clang warns is ignored because the feature is not enabled. SafeC has
// no overflow-behavior attribute and its integer arithmetic wraps
// unconditionally, so the typedef becomes a plain alias for int (wrap_int)
// and the ignored-attribute warning has nothing to map to. `main` added for
// run mode (the C file is syntax-only, no main).
type wrap_int = i32;

fn main() -> i32 {
    var x: wrap_int = 2147483647;
    x = x + 1;
    if (x != -2147483647 - 1) { return 1; }
    return 0;
}
