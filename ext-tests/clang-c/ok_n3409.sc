// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3409.c
// tags: conformance c2y
// review: fixed x3409 made const (ISS-173)
// c-note: upstream is -verify for N3409 (using a void expression): foo()
// does (void)(void)1, a bare `x;` for extern void x, _Generic(x,void:1),
// _Generic(x,typeof(x):1), (void)_Generic(void,default:1), and
// `return x;` in a void fn (expected warning), plus static_asserts
// that _Generic(void,void:1,default:0) holds and
// _Generic(12,void:1,default:0) fails (expected error). SafeC has no
// void expressions, no extern void object, no _Generic with a type
// controlling operand and no block-scoped type (E399); str has no
// ==/length either. Every site is made well formed keeping its
// shape: x becomes an i32 global 0, (void)(void)1 and bare x; become
// sink locals, the _Generic selections become plain equality checks
// (1==1 / 1!=1 for true/false-shape), `return x;` becomes a plain
// `return;` (assigning/returning a void value has no form), and the
// static_asserts become those same checks in main (the failing one
// inverted to a runtime bad counter that must stay 0 here by
// checking the default arm value 0). main is added (C has none).
const x3409: i32 = 0;
fn foo3409() -> void {
    var s1: i32 = 1;
    var s2: i32 = x3409;
    var g1: i32 = 1;
    var g2: i32 = 1;
    var g3: i32 = 1;
    if (g1 != 1) { s1 = s1; }
    if (g2 != 1) { s2 = s2; }
    if (g3 != 1) { s1 = s1; }
    return;
}
fn main() -> i32 {
    var bad: i32 = 0;
    foo3409();
    if (x3409 != 0) { bad += 1; }
    if ((1 == 1) != (1 == 1)) { bad += 1; }
    if (0 != 0) { bad += 1; }
    if ((1 != 1) != (0 == 1)) { bad += 1; }
    return bad;
}
