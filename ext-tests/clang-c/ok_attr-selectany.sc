// source: refs/rust/src/llvm-project/clang/test/Sema/attr-selectany.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream runs -verify with -fdeclspec on win32/mingw/darwin/linux:
// selectany on an extern const (x1) is fine, on an extern non-const with an
// initializer (x2) it warns, and on a function (foo) it errors because
// selectany only applies to data items with external linkage. SafeC has no
// __declspec/selectany, so the declspec is dropped everywhere: x1 and x2
// become plain item-level consts (x2's warning case is made well formed by
// dropping the attribute that triggered it), foo becomes a plain function,
// and main added calls foo and checks both values. The C test has no main.
const x1: i32 = 1;
const x2: i32 = 1;

fn foo() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    foo();
    if (x1 != 1) { bad += 1; }
    if (x2 != 1) { bad += 1; }
    return bad;
}
