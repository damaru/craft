// source: refs/rust/src/llvm-project/clang/test/Sema/typedef-variable-type.c
// tags: sema c99
// review: fixed E401 migration: 1 access to var global `a` wrapped in the statement form `unsafe { ... }`; kept mutable (const fn pointer is E511)
// c-note: upstream is only two identical declarations
// `typedef int (*a)[!.0];` under -Wno-typedef-redefinition, each with a
// "folded to constant array" warning. The `[!.0]` GNU extension folds to a
// fixed-size array (size 1), so `a` is the fn-pointer-to-array type
// `(i32) -> [1]i32`-shaped shape written as a `var` with a fn type pointing
// at an array-returning helper is not expressible directly: SafeC has no
// typedefs for fn types and array return values are invalid, so the
// declaration is kept as a plain fn-typed `var` (`(i32) -> i32`) whose value
// is the element accessor, which is callable in main. main is added for the
// run-mode area.
fn elem(idx: i32) -> i32 {
    var arr: [1]i32 = [7, ..];
    return arr[0] + idx * 0;
}

var a: (i32) -> i32 = elem;

fn main() -> i32 {
    var r: i32 = 0;
    unsafe { r = a(0); }
    return r - 7;
}
