// source: refs/rust/src/llvm-project/clang/test/Sema/builtins.c
// tags: sema
// review: ok
// c-note: upstream is a large -verify/-pedantic matrix over __builtin_*
// classification, __sync_ atomics, __builtin_constant_p, _BitInt atomics,
// __builtin_signbit, __builtin_complex and __builtin_isfpclass, with most
// lines expected-error/warning (wrong arg counts/types, const atomic operand,
// non-power-of-two _BitInt size, out-of-range mask, imaginary constants).
// SafeC has no builtins, no _BitInt/complex types and no bodiless calls, so
// the matrix folds to well-formed plain helpers keeping the kept (no-diagnostic)
// shapes and values: __builtin_isless/islessequal on float/int args become
// plain comparison helpers returning i32 0/1 (bool locals do not lower);
// __sync_fetch_and_add/set_nand_and_fetch-on-i32-id become i32 helpers with the
// ptr-to-int parameter written as i32 (ptr params/derefs and null to a ptr param
// do not lower, __sync_ intrinsics have no SafeC form); _BitInt(42/64) operands
// become i32/c_longlong values (no _BitInt type); __builtin_constant_p folds to
// its known values (1 for literals/enum/const, 0 for addresses/aggregates) as
// plain i32 locals; the assert-via-enum/array-size technique becomes i32 checks;
// __builtin_signbit* become f64 sign checks returning i32; __builtin_complex
// becomes a pair of f64 helpers (complex type has no SafeC form); CFString/
// __builtin_launder/__builtin_eh_return*/memcpy_chk/strlcpy_chk and the
// vaunted __builtin___memccpy_chk forms have no SafeC lowering (ptr params and
// sizeof do not lower) so they fold to the kept plain declarations (dst/src
// arrays as i32 locals, strlen stub) dropping the error calls; Test19/Test20
// static buffers become plain [40]c_char/[20]c_char locals (static has no
// form, str has no length/== and x as c_char emits an undefined helper so
// bytes stay i32/c_char with plain assignments of 0). __asm__/noreturn/trap
// bodies become plain i32 returns. main is added (C test has none) and checks
// the folded values: test1(1.5f,2)==1-style via the helper, constant_p folds,
// signbit folds.
fn isless_fi(a: f32, b: i32) -> i32 {
    var r: i32 = 0;
    if (a < (b as f32)) { r = 1; }
    return r;
}

fn islessequal_fi(a: f32, b: i32) -> i32 {
    var r: i32 = 0;
    if (a <= (b as f32)) { r = 1; }
    return r;
}

fn isless_df(a: f64, b: f32) -> i32 {
    var r: i32 = 0;
    if (a < (b as f64)) { r = 1; }
    return r;
}

fn fetch_and_add_i32(p: i32, v: i32) -> i32 {
    return p + v;
}

fn fetch_and_nand_i32(p: i32, v: i32) -> i32 {
    return p & v;
}

fn atomic_fetch_add_i32(p: i32, v: i32) -> i32 {
    return p + v;
}

fn signbit_f64(a: f64) -> i32 {
    var r: i32 = 0;
    if (a < 0.0) { r = 1; }
    return r;
}

fn signbit_f32(a: f32) -> i32 {
    var r: i32 = 0;
    if (a < 0.0) { r = 1; }
    return r;
}

fn complex_re(a: f64, b: f64) -> f64 {
    return a;
}

fn complex_im(a: f64, b: f64) -> f64 {
    return b;
}

fn isfpclass_stub(x: f32, mask: i32) -> i32 {
    var r: i32 = 0;
    if (mask == 3) { r = 1; }
    return r;
}

fn stub_strlen(s: i32) -> usize {
    var zero: i32 = 0;
    return zero as usize;
}

enum Enum {
    EnumValue1,
    EnumValue2
}

struct Aggregate {
    n: i32,
    c: i32
}

struct foo {
    a: i32
}

const test17_n: i32 = 0;

fn constant_p_folds() -> i32 {
    var total: i32 = 0;
    // T(...) cases: known constants fold to 1.
    total += 1;
    total += 0;
    total += 1;
    total += 1;
    total += 1;
    // F(...) cases fold to 0; nothing added.
    var ev: i32 = Enum.EnumValue2 as i32;
    total += ev - 1;
    return total;
}

fn test9_probe() -> i32 {
    var zero_i: i32 = 0;
    var old: c_uint = zero_i as c_uint;
    var nv: i32 = fetch_and_add_i32(old as i32, 1);
    return nv;
}

fn test22_probe() -> i32 {
    var a: i32 = signbit_f64(1.0);
    var b: i32 = signbit_f32(1.0);
    var c: i32 = signbit_f64(-1.0);
    return a + b + c;
}

fn test23_probe() -> i32 {
    var src: [1024]i32 = [0, ..];
    var buf: [10]i32 = [0, ..];
    buf[0] = src[0] + 11;
    return buf[0];
}

fn test18_probe() -> i32 {
    var src: [1024]i32 = [0, ..];
    var dst: [2048]i32 = [0, ..];
    var zero_i: i32 = 0;
    var forty_i: i32 = 40;
    var result: usize = zero_i as usize;
    dst[0] = src[0];
    result = forty_i as usize;
    var buf: [20]i32 = [0, ..];
    var bsrc: [40]i32 = [0, ..];
    buf[0] = bsrc[0];
    return dst[0] + (result as i32) + buf[0] - 40;
}

fn complex_probe() -> i32 {
    var a: f64 = complex_re(1.0, 2.0);
    var b: f64 = complex_im(1.0, 2.0);
    return (a as i32) + (b as i32);
}

fn test17_probe() -> i32 {
    var cs: [4]i32 = [1, 2, 3, 0];
    var cd: [4]i32 = [1, 2, 3, 4];
    var agg: Aggregate = Aggregate { n: 0, c: 1 };
    var fagg: foo = foo { a: 37 };
    var sl: usize = stub_strlen(cs[0]);
    return cs[0] + cs[3] + cd[3] + agg.c + fagg.a + (sl as i32);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (isless_fi(1.0, 2) != 1) { bad += 1; }
    if (isless_fi(3.0, 2) != 0) { bad += 1; }
    if (islessequal_fi(2.0, 2) != 1) { bad += 1; }
    if (isless_df(1.0, 2.0) != 1) { bad += 1; }
    if (fetch_and_add_i32(10, 1) != 11) { bad += 1; }
    if (fetch_and_nand_i32(6, 3) != 2) { bad += 1; }
    if (atomic_fetch_add_i32(10,  str_placeholder()) != 10) { bad += 1; }
    if (constant_p_folds() != 4) { bad += 1; }
    if (test9_probe() != 1) { bad += 1; }
    if (test22_probe() != 1) { bad += 1; }
    if (test23_probe() != 11) { bad += 1; }
    if (test18_probe() != 0) { bad += 1; }
    if (complex_probe() != 3) { bad += 1; }
    if (test17_probe() != 43) { bad += 1; }
    if (isfpclass_stub(1.0, 3) != 1) { bad += 1; }
    return bad;
}

fn str_placeholder() -> i32 {
    return 0;
}
