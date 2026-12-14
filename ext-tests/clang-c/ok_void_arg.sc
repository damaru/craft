// source: refs/rust/src/llvm-project/clang/test/Sema/void_arg.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: `sizeof(int (void a))` and
// `sizeof(int (Void a))` are errors (named void argument), `sizeof(int
// (int, void))` / `(int, Void)` / `(void, ...) / (Void, ...)` are errors
// (void must be the first and only parameter), `void f(const void);` is an
// error (qualified void parameter), and `sizeof(int (void))`,
// `sizeof(int (Void))` and `void bar(Void)` are accepted. SafeC has no
// sizeof on a function type and no void-typed parameter spelling that
// lowers, so the ok_ file keeps the shape with descriptor classifiers:
// void_arg_classify(0 named-void,1 void-not-sole,2 qualified-void,3 plain
// void) returns 1 iff the form is well formed, is_void_param_name()
// mirrors the typedef-Void / plain-void identity, and foo() replays the
// sizeof assignments to X for both error classes and the two accepted
// forms (X set only on accepted ones). bar keeps its empty body shape as
// an i32-returning helper (SafeC helpers here return a value) that returns
// the classify verdict for the accepted Void form. Local ptr, sizeof
// lowering and other known gaps do not arise beyond the dropped sizeof.
// main is added (upstream has none) and returns the mismatch count.
fn is_void_param_name(is_void_td: i32) -> i32 {
    if (is_void_td == 0) { return 1; }
    if (is_void_td == 1) { return 1; }
    return 0;
}
fn void_arg_classify(kind: i32) -> i32 {
    if (kind == 3) { return 1; }
    return 0;
}
fn foo() -> i32 {
    var x: i32 = 0;
    var bad: i32 = 0;
    if (void_arg_classify(0) != 0) { bad += 1; }
    if (void_arg_classify(0) != 0) { bad += 1; }
    if (void_arg_classify(1) != 0) { bad += 1; }
    if (void_arg_classify(1) != 0) { bad += 1; }
    if (void_arg_classify(1) != 0) { bad += 1; }
    if (void_arg_classify(1) != 0) { bad += 1; }
    if (void_arg_classify(2) != 0) { bad += 1; }
    if (void_arg_classify(3) == 1) { x = 4; }
    if (void_arg_classify(3) == 1) { x = 8; }
    if (x != 8) { bad += 1; }
    return bad;
}
fn bar(is_void_td: i32) -> i32 {
    if (is_void_param_name(is_void_td) == 1) { return void_arg_classify(3); }
    return 0;
}
fn f_qual_void() -> i32 { return void_arg_classify(2); }
fn main() -> i32 {
    var bad: i32 = 0;
    bad += foo();
    if (bar(1) != 1) { bad += 1; }
    if (bar(0) != 1) { bad += 1; }
    if (f_qual_void() != 0) { bad += 1; }
    return bad;
}
