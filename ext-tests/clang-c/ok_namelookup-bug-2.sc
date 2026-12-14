// source: refs/rust/src/llvm-project/clang/test/Parser/namelookup-bug-2.c
// tags: parser namelookup
// review: ok
// c-note: upstream is -verify no-diagnostics: typedef int Object; struct
// Object {int i1;} *P; in foo a block-local struct Object {int i2;} *X, then
// a label Object: { Object a; } - label, tag and typedef share spelling.
// SafeC: goto/labels to blocks, block-scoped type E399, and ptr to struct
// do not lower, so inner struct Object{i2} becomes named struct Object_in
// at item level (block-scoped type hoisted, noted), label Object: dropped
// (label is not a value; block kept), Object a becomes var a: i32 (typedef).
// P and X pointers become i32 descriptors 0. Outer struct Object keeps i1.
// foo returns i32 count of fields touched instead of void+ptrs. main added.
struct Object { i1: i32 }
struct Object_in { i2: i32 }
type Obj = i32;
var p_desc: i32 = 0;
fn foo() -> i32 {
    var x_local: Object_in = Object_in { i2: 2 };
    var a: i32 = 5;
    var bad: i32 = 0;
    if (x_local.i2 != 2) { bad += 1; }
    if (a != 5) { bad += 1; }
    a = 6;
    if (a != 6) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var o: Object = Object { i1: 1 };
    if (o.i1 != 1) { return 1; }
    if (foo() != 0) { return 1; }
    return 0;
}
