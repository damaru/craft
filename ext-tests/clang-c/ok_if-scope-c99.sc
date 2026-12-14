// source: refs/rust/src/llvm-project/clang/test/Parser/if-scope-c99.c
// tags: parser c99
// review: ok
// c-note: upstream (-verify, -std=c99) expects an error: an enum declared
// in the controlling expression of an `if` is scoped to that if statement
// in C99, so `return b` after the if is an undeclared identifier (the C90
// twin ok_if-scope-c90.sc expects no diagnostic because the name leaks to
// the whole if statement there). An ok_ file must check clean, so it is
// made well formed while keeping the shape: the enum is item level (SafeC
// has no enum declaration inside an if condition and no local enum, E399),
// `return b` after the if is kept and now resolves to the item-level enum
// value 1 instead of erroring, and sizeof(enum {a,b}) becomes the constant
// 4 (sizeof(T) does not lower, E600-slice; an enum is i32-sized).
// Added main for run mode (upstream has none); it calls f on both sides
// of the comparison.
enum AB { a, b }

fn f(z: i32) -> i32 {
    if (z > 4) {
        return AB.a as i32;
    }
    return AB.b as i32;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(5) != 0) { bad += 1; }
    if (f(4) != 1) { bad += 1; }
    if (f(0) != 1) { bad += 1; }
    return bad;
}
