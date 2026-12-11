// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; #define plus + is resolved by hand and the
// c-note: statement written with explicit sequencing: the C
// c-note: a = 1 plus++b expands to a = 1 + ++b (not 1 +++ b). SafeC has
// c-note: no ++, so b is incremented explicitly first (the use of the
// c-note: new value in the addition is sequenced by hand).
fn foo() -> void {
    var a: i32 = 0;
    var b: i32 = 1;
    b += 1;
    a = 1 + b;
    return;
}
