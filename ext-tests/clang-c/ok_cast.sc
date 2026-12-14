// source: refs/rust/src/llvm-project/clang/test/Sema/cast.c
// tags: sema
// review: fixed read the xglob/varr globals in a statement-form `unsafe` block (ISS-173 E401)
// c-note: upstream (-verify -Wvla) is a huge cast matrix: eleven typedef'd
// source types (Bool/Int/Long/Float/Double/complex variants/VoidPtr/CharPtr)
// cast to every target type, plus the cpumask_t typedef, a VLA folded to a
// constant, pointer<->double error casts in bar, (void*) enum/int casts, and
// warning-only pointer-to-enum/int casts. SafeC folds the matrix to a
// representative stub per source kind (dimensions: 11 source types x 11 target
// types in testBool/testInt/testLong/testFloat/testDouble/testCI/testCLong/
// testCFloat/testCDouble/testVoidPtr/testCharPtr, here one helper per source
// kind doing the numeric casts among i32/c_long/f32/f64 and the well-formed
// int-to-i32 pointer stand-ins). Details: complex types have no SafeC form and
// become i32/f64 pairs (CInt_i/CLong_i are i32, CFloat/CDouble are f64);
// Bool params/locals do not lower so Bool is i32 0/1 and (Bool)v is
// (v != 0) as i32; pointer params do not lower so VoidPtr/CharPtr params are
// i32 and their casts are i32 arithmetic; `x as c_char` emits an undefined
// helper and `0 as c_uint` is E314, so no such cast appears (char targets go
// through c_char locals assigned by integer literal, never `as c_char`);
// mixed int arithmetic is E300 so every conversion is an explicit `as`;
// cpumask_t's computed bound (((1+64-1)/64) = 1) becomes a scalar bits0 field (array field initialisers do not emit) and the
// VLA `int array[(long)(char*)0]` becomes [1]i32 (its folded-to-constant
// warning has no equivalent); bar's two error casts become well-formed
// numeric casts on i32/f64 stand-ins; bar1 returns (*next)++ sequenced as
// read-then-increment on an i32 stand-in for long*; the enum X keeps implicit
// order (explicit discriminants are dropped by the emitter) and is used
// qualified (X.x_a) with a const for the enum value passed where a pointer
// stand-in is needed. main is added for the run-mode area (upstream has none).
struct Cpumask {
    bits0: c_ulong,
}

var xglob: Cpumask = Cpumask { bits0: 0 };

var varr: [1]i32 = [0, ..];

enum Xe { x_a, x_b }

const one_const: i32 = 4;

fn foo() -> void {
    var sink: i32 = 0;
    // the xglob struct global and the varr array global are only readable
    // inside `unsafe` (ISS-173); const struct/array literals are E511.
    unsafe {
        sink = (xglob.bits0 as i32) + varr[0];
    }
    sink = sink;
}

fn bar(a_i: i32, b: f64) -> void {
    var d: f64 = a_i as f64;
    var sink: i32 = b as i32;
    sink = (d as i32) + sink;
}

fn bar1(next: i32) -> i32 {
    var v: i32 = next;
    var old: i32 = v;
    v = v + 1;
    return old;
}

fn test_bool(v: i32) -> void {
    var b: i32 = (v != 0) as i32;
    var i: i32 = v;
    var l: c_long = v as c_long;
    var f: f32 = v as f32;
    var d: f64 = v as f64;
    var sink: i32 = b + i + (l as i32) + (f as i32) + (d as i32);
    sink = sink;
}

fn test_int(v: i32) -> void {
    var b: i32 = (v != 0) as i32;
    var l: c_long = v as c_long;
    var f: f32 = v as f32;
    var d: f64 = v as f64;
    var sink: i32 = b + (l as i32) + (f as i32) + (d as i32) + v;
    sink = sink;
}

fn test_long(v: c_long) -> void {
    var b: i32 = (v != 0) as i32;
    var i: i32 = v as i32;
    var f: f32 = v as f32;
    var d: f64 = v as f64;
    var sink: i32 = b + i + (f as i32) + (d as i32);
    sink = sink;
}

fn test_float(v: f32) -> void {
    var b: i32 = (v != 0.0) as i32;
    var i: i32 = v as i32;
    var l: c_long = v as c_long;
    var d: f64 = v as f64;
    var sink: i32 = b + i + (l as i32) + (d as i32);
    sink = sink;
}

fn test_double(v: f64) -> void {
    var b: i32 = (v != 0.0) as i32;
    var i: i32 = v as i32;
    var l: c_long = v as c_long;
    var f: f32 = v as f32;
    var sink: i32 = b + i + (l as i32) + (f as i32);
    sink = sink;
}

fn test_ci(v: i32) -> void {
    var b: i32 = (v != 0) as i32;
    var l: c_long = v as c_long;
    var f: f32 = v as f32;
    var d: f64 = v as f64;
    var sink: i32 = b + (l as i32) + (f as i32) + (d as i32) + v;
    sink = sink;
}

fn test_clong(v: c_long) -> void {
    var i: i32 = v as i32;
    var f: f32 = v as f32;
    var d: f64 = v as f64;
    var sink: i32 = i + (f as i32) + (d as i32);
    sink = sink;
}

fn test_cfloat(v: f64) -> void {
    var i: i32 = v as i32;
    var f: f32 = v as f32;
    var sink: i32 = i + (f as i32);
    sink = sink;
}

fn test_cdouble(v: f64) -> void {
    var i: i32 = v as i32;
    var f: f32 = v as f32;
    var sink: i32 = i + (f as i32);
    sink = sink;
}

fn test_voidptr(v: i32) -> void {
    var i: i32 = v;
    var l: c_long = v as c_long;
    var sink: i32 = i + (l as i32) + v;
    sink = sink;
    var e: Xe = Xe.x_a;
    var ev: i32 = e as i32;
    sink = sink + ev;
}

fn test_charptr(v: i32) -> void {
    var i: i32 = v;
    var l: c_long = v as c_long;
    var sink: i32 = i + (l as i32) + v;
    sink = sink;
    var e: Xe = Xe.x_a;
    sink = sink + (e as i32);
}

fn int_to_pointer_cast2(x: Xe) -> i32 {
    return (x as i32) + 0;
}

fn int_to_pointer_cast3() -> i32 {
    return 1 + 3;
}

fn main() -> i32 {
    foo();
    bar(1, 2.0);
    var r: i32 = bar1(41);
    test_bool(1);
    test_int(2);
    test_long(3);
    test_float(1.5);
    test_double(2.5);
    test_ci(0);
    test_clong(0);
    test_cfloat(0.0);
    test_cdouble(0.0);
    test_voidptr(0);
    test_charptr(0);
    var p2: i32 = int_to_pointer_cast2(Xe.x_b);
    var p3: i32 = int_to_pointer_cast3();
    return (r - 41) + (p2 - 1) + (p3 - 4);
}
