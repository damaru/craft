// source: refs/rust/src/llvm-project/clang/test/Parser/declspec-recovery.c
// tags: parser msvc
// review: ok
// c-note: upstream (-triple i386-pc-unknown, -verify) expects the error
// "'__declspec' attributes are not enabled" twice: on
// `__declspec(naked) void f(void) {}` (leading position, unlike the
// supported trailing form) and on a struct member
// `__declspec(property(get=Getter, put=Setter)) int X;`. The point of the
// test is error recovery (parsed as no-diagnostics otherwise). An ok_
// file must be well formed, so both declspecs are dropped (SafeC has no
// __declspec anywhere; cf. ok_declspec-supported.sc): f is a plain empty
// fn and S a plain struct { X, Y }. Main added for run mode (no C main).
fn f() -> void {
}

struct S {
    X: i32,
    Y: i32,
}

fn main() -> i32 {
    f();
    var sv: S = S { X: 1, Y: 2 };
    if (sv.X != 1) { return 1; }
    if (sv.Y != 2) { return 2; }
    return 0;
}
