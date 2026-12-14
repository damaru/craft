// source: refs/rust/src/llvm-project/clang/test/Sema/attr-ms-forceinline.c
// tags: sema ms-extensions c23
// review: ok
// c-note: upstream expects warnings for [[msvc::forceinline]] on a
// statement, [[msvc::forceinline_calls]] on a function, and errors for
// either attribute with arguments, in both -fms-extensions and non-ms
// modes. SafeC has no attributes, so each function becomes a plain fn with
// its C signature and the call sites become plain calls; the
// attribute-with-argument declarations (func3, and the "foo"-arg call in
// func4) are kept as plain fns/calls so the shapes survive. No diagnostics
// can be produced. Added main returning 0 (upstream is -fsyntax-only,
// no main).
fn foo() -> void {
}

fn func() -> void {
}

fn stmt_forceinline() -> void {
    func();
}

fn func2() -> void {
}

fn stmt_forceinline_calls() -> void {
    foo();
}

fn func3() -> void {
}

fn func4() -> void {
    foo();
}

fn main() -> i32 {
    stmt_forceinline();
    stmt_forceinline_calls();
    func4();
    return 0;
}
