// source: refs/rust/src/llvm-project/clang/test/Parser/declspec-supported.c
// tags: parser msvc
// review: fixed added main so the file links (upstream is a -fsyntax-only test with no main) and refreshed the c-note
// c-note: expected-no-diagnostics upstream. The C test only checks that
// __declspec(naked) on a function and __declspec(property(...)) on a struct
// member parse under -fms-extensions/-fdeclspec. SafeC has no __declspec, so
// the attributes are dropped: f is a plain empty fn and S is a plain struct
// with both members (the property accessors Getter/Setter are not declared in
// the C file either). main added so the emitted program links (C has none).
fn main() -> i32 {
    return 0;
}

fn f() -> void {
}

struct S {
    X: i32,
    Y: i32,
}
