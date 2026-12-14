// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3364.c
// tags: conformance c2y
// review: fixed the six float globals stay var (E603), their reads moved into statement-form unsafe (ISS-173)
// c-note: upstream is expected-no-diagnostics with FileCheck on the
// emitted LLVM IR (@f1 = global float +snan(0x200000), @f3 = -snan,
// likewise for double and long double): initializing from a signaling
// NAN, optionally with unary +/-, must preserve the SNAN at
// translation time. SafeC has no SNAN literal, no FLT_SNAN builtin
// macro, and a float in compile-time code is E603, so no const SNAN
// items can be built; the IR CHECK shape (sign and bit pattern) has
// no SafeC equivalent and drops. The six float/double globals keep
// their names and types as var items initialised to 0.0 (the
// well-formed remainder; long double has no SafeC type and its three
// globals drop, named here). Signalling-ness cannot be checked at
// runtime without trapping, so main (added; C has none) only checks
// that copying each global preserves the value (+x and -x forms are
// sequenced as plain copies / negation of the zero initial value).
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
var f1: f32 = 0.0;
var f2: f32 = 0.0;
var f3: f32 = 0.0;
var d1: f64 = 0.0;
var d2: f64 = 0.0;
var d3: f64 = 0.0;

fn main() -> i32 {
    var bad: i32 = 0;
    var a: f32 = 0.0;
    var b: f32 = 0.0;
    var c: f32 = 0.0;
    var x: f64 = 0.0;
    var y: f64 = 0.0;
    var z: f64 = 0.0;
    unsafe {
        a = f1;
        b = f2;
        c = f3;
        x = d1;
        y = d2;
        z = d3;
    }
    if (a != 0.0) { bad += 1; }
    if (b != 0.0) { bad += 1; }
    if (c != 0.0) { bad += 1; }
    if (x != 0.0) { bad += 1; }
    if (y != 0.0) { bad += 1; }
    if (z != 0.0) { bad += 1; }
    if ((0.0 - a) != 0.0) { bad += 1; }
    if ((0.0 - x) != 0.0) { bad += 1; }
    return bad;
}
