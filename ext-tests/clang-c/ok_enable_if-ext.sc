// source: refs/rust/src/llvm-project/clang/test/Sema/enable_if-ext.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only for the clang enable_if attribute in both
// spellings (enable_if / __enable_if__) with condition 1 and 0, before and
// after #pragma clang system_header (which suppresses the pedantic warning
// that enable_if is a clang extension). SafeC has no attributes and no
// overloadable functions, so each attributed function f..m keeps its name
// and becomes a plain void fn whose body is empty; the enable_if condition
// (1 vs 0) and spelling have no SafeC counterpart and are dropped, as is the
// pragma. The include guard is dropped (single translation). Added main
// returning 0 (upstream has no main); it calls all eight functions.
fn f() -> void { }
fn g() -> void { }
fn h() -> void { }
fn i() -> void { }
fn j() -> void { }
fn k() -> void { }
fn l() -> void { }
fn m() -> void { }

fn main() -> i32 {
    f();
    g();
    h();
    i();
    j();
    k();
    l();
    m();
    return 0;
}
