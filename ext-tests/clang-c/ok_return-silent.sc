// source: refs/rust/src/llvm-project/clang/test/Sema/return-silent.c
// tags: sema
// review: ok
// c-note: upstream is expected-no-diagnostics with -Wno-return-type: t14 is
// `int t14(void) { return; }` (bare return in a non-void fn, warning
// suppressed) and t15 is `void t15(void) { return 1; }` (value returned from
// a void fn). SafeC requires a value in an i32 fn and forbids a value in a
// void fn, and an ok_ file must check and run, so t14's bare return becomes
// `return 0;` and t15's `return 1;` becomes a bare `return;` -- both kept in
// shape, well formed. fn main added (the C test has none); it calls t14 and
// checks the sentinel, and calls t15 for its (discarded) effect.
fn t14() -> i32 {
    return 0;
}

fn t15() -> void {
    return;
}

fn main() -> i32 {
    var n: i32 = t14();
    if (n != 0) {
        return 1;
    }
    t15();
    return 0;
}
