// source: refs/rust/src/llvm-project/clang/test/Sema/typedef-prototype.c
// tags: sema
// review: fixed E401 migration: 1 access to var global `alias` wrapped in the statement form `unsafe { ... }`; kept mutable (const fn pointer is E511)
// c-note: upstream is a bare typedef'd function type plus a prototype and a
// definition that match it (`typedef int unary_int_func(int);`, then
// `unary_int_func add_one;` and its definition). SafeC fn types are written
// inline as `(i32) -> i32`, so the typedef itself is dropped and the shape is
// kept two ways: a `var` of the fn type initialised from the definition, and
// the definition `add_one` itself. main is added for the run-mode area and
// calls both, expecting 42.

fn add_one(arg: i32) -> i32 {
    return arg + 1;
}

var alias: (i32) -> i32 = add_one;

fn main() -> i32 {
    var r: i32 = add_one(41);
    var t: i32 = 0;
    unsafe { t = alias(41); }
    return r - 42 + t - 42;
}
