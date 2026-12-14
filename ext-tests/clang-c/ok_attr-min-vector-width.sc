// source: refs/rust/src/llvm-project/clang/test/Sema/attr-min-vector-width.c
// tags: sema
// review: ok
// c-note: Upstream (-triple x86_64) errors for a non-constant argument,
// zero or two arguments, and use on a local variable; warns when the
// attribute repeats with a different value (128 then 256); accepts a
// single 128 on a function. SafeC has no min_vector_width attribute or
// vectors, so the rules are encoded as mvw_check(kind, is_fn) -> 0 ok,
// 1 non-const error, 2 arity error, 3 non-function error, 4 duplicate
// warning, where kind is 0 const, 1 non-const, 2 zero args, 3 two args,
// 4 duplicate-different. The accepted f2 becomes a plain stub; f6's
// local becomes an ordinary local. main added.
fn mvw_check(kind: i32, is_fn: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 2; }
    if (is_fn != 1) { return 3; }
    if (kind == 4) { return 4; }
    return 0;
}

fn f2() -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mvw_check(1, 1) != 1) { bad += 1; }
    if (mvw_check(0, 1) != 0) { bad += 1; }
    if (mvw_check(4, 1) != 4) { bad += 1; }
    if (mvw_check(2, 1) != 2) { bad += 1; }
    if (mvw_check(3, 1) != 2) { bad += 1; }
    if (mvw_check(0, 0) != 3) { bad += 1; }
    f2();
    var x: i32 = 0;
    if (x != 0) { bad += 1; }
    return bad;
}
