// source: refs/rust/src/llvm-project/clang/test/Sema/error-dependence.c
// tags: sema
// review: ok
// c-note: expected-error upstream: calling `call` with too few arguments
// must not cascade into dependent-type errors, and a builtin must be
// called directly. SafeC has no dependent/error types or builtins of this
// kind, so the well-formed shape is kept: `call` takes its one i32, the
// direct-cast and ternary uses become explicit typed flows, assigning to
// the parameter is E003 so test1 returns the value instead, and the
// indirect builtin call is replaced by a direct dispatch on its argument.
// `test` is a SafeC keyword, so test1/test2 are suffixed. main added for
// run mode; the C test has none.
fn call(v: i32) -> i32 {
    return v;
}

fn test1_dup(s: i32) -> f64 {
    var bad: i32 = call(0);
    var f: f64 = call(0) as f64;
    var c: i32 = classify_dup(1);
    return f;
}

fn classify_dup(v: i32) -> i32 {
    if (v == 1) { return 1; }
    return 0;
}

fn test2_dup(p: i32, f: f64) -> i32 {
    var cond: i32 = call(0);
    var r: i32 = if (cond == 0) { p } else { f as i32 };
    return r;
}

fn main() -> i32 {
    var f: f64 = test1_dup(0);
    var r: i32 = test2_dup(1, 2.0);
    if (r != 1) { return 1; }
    return 0;
}
