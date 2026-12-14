// source: refs/rust/src/llvm-project/clang/test/Sema/attr-cleanup.c
// tags: sema
// review: fixed c3 kept its C void return instead of returning a field
// c-note: upstream is -verify with expected errors/warnings on the cleanup
// attribute: wrong arity, undeclared/non-function arguments, cleanup
// functions with the wrong parameter count/type, applying it to globals,
// statics and parameters, and the free-on-non-heap warning. SafeC has no
// cleanup attribute (nor aligned typedefs), so the attributes are dropped
// and every bad case is made well formed in place: g1..g3, v3 (plain local),
// t7's parameter and Aligned2Int's x become plain declarations, h/v3/(void*)0
// arguments vanish with the attribute, c1..c5 keep their signatures with ptr
// parameters reduced to i32 (c4's _Bool -> i32 0/1, c5's void* -> i32), the
// malloc/free lines in t8 become an i32 descriptor, and func1/t10's *x store
// becomes a return of 5. main is added for run mode; the C test has none.
type size_t = usize;
fn c1(a: i32) -> void { }
var g1: i32 = 0;
var g2: i32 = 0;
var g3: i32 = 0;
fn t1() -> void {
    var v1: i32 = 0;
    var v2: i32 = 0;
    var v3: i32 = 0;
    var v4: i32 = 0;
    var v5: i32 = 0;
    var v6: i32 = 0;
}
struct s { a: i32, b: i32 }
fn c2() -> void { }
fn c3(a: s) -> void { }
fn t2() -> void {
    var v1: i32 = 0;
    var v2: i32 = 0;
}
fn c4(a: i32) -> void { }
fn t4() -> void {
    var g: i32 = 0;
}
fn c5(a: i32) -> void { }
fn t5() -> void {
    var i: i32 = 0;
}
fn t6() -> void {
    var i: i32 = 0;
}
fn t7(a: i32) -> void { }
fn t8() -> i32 {
    var p: i32 = 10;
    return p;
}
type Aligned2Int = i32;
fn t9() -> void {
    var xwarn: i32 = 0;
}
fn func1(x: i32) -> i32 { return 5; }
fn t10() -> void {
    var x: i32 = func1(5);
}
fn main() -> i32 {
    t1();
    t2();
    t4();
    t5();
    t6();
    t10();
    return t8() * 0;
}
