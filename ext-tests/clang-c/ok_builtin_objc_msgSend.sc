// source: refs/rust/src/llvm-project/clang/test/Sema/builtin_objc_msgSend.c
// tags: sema objc
// review: fixed main added (the file had no main and never linked)
// c-note: expected-no-diagnostics upstream. The C test only declares the
// Objective-C runtime types and objc_msgSend. SafeC has no Objective-C: the
// structs are translated by name (with ptr fields), and the variadic extern
// declaration becomes a function with an empty body because a variadic fn
// cannot be declared without a body outside a compiler-provided unit.
struct objc_class { }
struct objc_selector { }
struct objc_object { isa: ptr objc_class }

type Class = ptr objc_class;
type id = ptr objc_object;
type SEL = ptr objc_selector;

fn objc_msgSend(self_: id, op: SEL) -> id {
    return self_;
}

fn main() -> i32 {
    var o: id = null;
    var s: SEL = null;
    var r: id = objc_msgSend(o, s);
    if (r != o) { return 1; }
    return 0;
}
