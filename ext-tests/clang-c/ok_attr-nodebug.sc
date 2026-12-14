// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nodebug.c
// tags: sema
// review: ok
// c-note: upstream expects a warning for nodebug on a function parameter
// (it applies to typedefs, functions, function pointers, ObjC methods and
// variables, not parameters) and an error for nodebug(2). SafeC has no
// attributes, so the global `a`, the well-formed t1, and the
// with-argument t2 all become plain items with their C signatures; the
// parameter case b keeps its i32 parameter and its local b. No
// diagnostics can be produced. Added main returning 0 (upstream is
// -fsyntax-only, no main).
var a: i32 = 0;

fn b(p: i32) -> void {
    var v: i32 = 0;
    if (v + p != 0) { }
}

fn t1() -> void {
}

fn t2() -> void {
}

fn main() -> i32 {
    b(1);
    t1();
    t2();
    return 0;
}
