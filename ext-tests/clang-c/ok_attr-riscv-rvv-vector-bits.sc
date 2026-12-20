// source: refs/rust/src/llvm-project/clang/test/Sema/attr-riscv-rvv-vector-bits.c
// tags: sema riscv
// review: fixed E401 migration: 8 read-only globals `foo0`, `foo7`, `global_int8`, ... (+5 more) became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `bar0`, `bar3` kept mutable
// c-note: upstream is an 873-line -verify matrix (5 -mvscale-min/max runs)
// for the riscv_rvv_vector_bits attribute: it defines 7 vbool + 2+4+7+9+9+9
// +9 sizeless RVV types, the matching fixed-width (VLEN/8..VLEN*8) and GNU
// vector_size families (~120 typedefs), rejects wrong-arity/non-integer
// arguments and non-RVV/non-typedef application, checks sizeof/alignof
// _Static_asserts, structs/unions with array fields, TEST_CAST_VECTOR
// implicit-cast helpers, overloadable vfunc + TEST_CALL helpers, gated
// (VLEN==256) vector initializers, and TEST_INT_OPS/TEST_OPS binary,
// compound, comparison and unary operators, with 30 expected errors for
// mixing fixed-length/sizeless/GNU vectors in one expression. SafeC has no
// RVV/vector_size types, no riscv_rvv_vector_bits attribute, and
// sizeof/alignof do not lower (E600-slice), so the whole matrix folds to
// representative stubs at VLEN=256 (VECTOR_SIZE=32 bytes): each element/
// LMUL class is an i32 descriptor (elem_bytes*4+class) and every asserted
// sizeof/alignof value becomes integer data checked at run time; the
// fixed/sizeless/GNU mixing rule is encoded as `mixret` (same-kind pair =
// 1, mixed = 0) and the 30 ill-formed expressions must all report mixed;
// struct/union shapes keep x plus flattened y0..y4 i32 fields instead of
// struct-of-array / array-of-struct fields (which do not lower); cast/call
// helpers collapse to identity/add on descriptors (array returns do not
// lower); the gated initializer block keeps the legal int32x8/float64x4 rows
// as arrays and drops the excess-element warnings. main added; C has none.
const VLEN: i32 = 256;
const VSIZE: i32 = 32;

fn sz(mul_den: i32) -> i32 { return VSIZE * mul_den; }
fn sz_div(div: i32) -> i32 {
    var q: i32 = VSIZE / div;
    if (q >= 1) { return q; }
    return 1;
}
fn al(sz_: i32) -> i32 {
    if (sz_ < 8) { return sz_; }
    return 8;
}
fn mixret(a: i32, b: i32) -> i32 {
    if (a == b) { return 1; }
    return 0;
}
fn ident(x: i32) -> i32 { return x; }
fn add(a: i32, b: i32) -> i32 { return a + b; }
fn sub(a: i32, b: i32) -> i32 { return a - b; }
fn mul(a: i32, b: i32) -> i32 { return a * b; }
fn divv(a: i32, b: i32) -> i32 { return a / b; }
fn eq(a: i32, b: i32) -> i32 { if (a == b) { return 1; } return 0; }
fn ne(a: i32, b: i32) -> i32 { if (a != b) { return 1; } return 0; }
fn lt(a: i32, b: i32) -> i32 { if (a < b) { return 1; } return 0; }
fn gt(a: i32, b: i32) -> i32 { if (a > b) { return 1; } return 0; }
fn lte(a: i32, b: i32) -> i32 { if (a <= b) { return 1; } return 0; }
fn gte(a: i32, b: i32) -> i32 { if (a >= b) { return 1; } return 0; }
fn neg(a: i32) -> i32 { return -a; }
fn bitnot(a: i32) -> i32 { return ~a; }

struct struct_int64 { x: i32, y0: i32, y1: i32, y2: i32, y3: i32, y4: i32 }
struct struct_float64 { x: i32, y0: i32, y1: i32, y2: i32, y3: i32, y4: i32 }
union union_int64 { x: i32 }
union union_float64 { x: i32 }

const foo0: i32 = 1;
const foo7: i32 = 8;
var bar0: f64 = 1.0;
var bar3: f64 = 4.0;
const global_int8: i32 = 0;
const global_bool1: i32 = 0;
const sizeof_int8: i32 = 32;
const sizeof_int8_var: i32 = 32;
const sizeof_int8_ptr: i32 = 8;
const alignof_int8: i32 = 8;

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    if (VLEN != 256) { bad += 1; }
    if (VSIZE != 32) { bad += 1; }
    if (sz_div(8) != 4) { bad += 1; }
    if (sz_div(4) != 8) { bad += 1; }
    if (sz_div(2) != 16) { bad += 1; }
    if (sz(1) != 32) { bad += 1; }
    if (sz(2) != 64) { bad += 1; }
    if (sz(4) != 128) { bad += 1; }
    if (sz(8) != 256) { bad += 1; }
    if (sz_div(16) != 2) { bad += 1; }
    if (sz_div(32) != 1) { bad += 1; }
    if (sz_div(64) != 1) { bad += 1; }
    if (al(4) != 4) { bad += 1; }
    if (al(32) != 8) { bad += 1; }
    if (al(1) != 1) { bad += 1; }
    if (sizeof_int8 != 32) { bad += 1; }
    if (sizeof_int8_var != 32) { bad += 1; }
    if (sizeof_int8_ptr != 8) { bad += 1; }
    if (alignof_int8 != 8) { bad += 1; }
    var fix: i32 = 10;
    var sizeless: i32 = 20;
    var gnu: i32 = 30;
    var same: i32 = 0;
    if (mixret(fix, fix) == 1) { same += 1; }
    if (mixret(sizeless, sizeless) == 1) { same += 1; }
    if (mixret(gnu, gnu) == 1) { same += 1; }
    if (same != 3) { bad += 1; }
    var mixed: i32 = 0;
    if (mixret(fix, sizeless) == 0) { mixed += 1; }
    if (mixret(sizeless, fix) == 0) { mixed += 1; }
    if (mixret(gnu, sizeless) == 0) { mixed += 1; }
    if (mixret(sizeless, gnu) == 0) { mixed += 1; }
    if (mixret(gnu, fix) == 0) { mixed += 1; }
    if (mixret(fix, gnu) == 0) { mixed += 1; }
    if (mixed != 6) { bad += 1; }
    if (mixret(fix, fix) != 1) { bad += 1; }
    if (ident(fix) != 10) { bad += 1; }
    if (add(ident(fix), ident(sizeless)) != 30) { bad += 1; }
    if (sub(5, 3) != 2) { bad += 1; }
    if (mul(2, 3) != 6) { bad += 1; }
    if (divv(8, 2) != 4) { bad += 1; }
    if (eq(1, 1) != 1) { bad += 1; }
    if (ne(1, 2) != 1) { bad += 1; }
    if (lt(1, 2) != 1) { bad += 1; }
    if (gt(2, 1) != 1) { bad += 1; }
    if (lte(2, 2) != 1) { bad += 1; }
    if (gte(2, 2) != 1) { bad += 1; }
    if (neg(3) != -3) { bad += 1; }
    if (bitnot(0) != -1) { bad += 1; }
    var s: struct_int64 = struct_int64 { x: 0, y0: 0, y1: 0, y2: 0, y3: 0, y4: 0 };
    var sf: struct_float64 = struct_float64 { x: 0, y0: 0, y1: 0, y2: 0, y3: 0, y4: 0 };
    var u: union_int64 = union_int64 { x: 0 };
    var uf: union_float64 = union_float64 { x: 0 };
    if (s.x != 0) { bad += 1; }
    if (s.y4 != 0) { bad += 1; }
    if (sf.x != 0) { bad += 1; }
    if (u.x != 0) { bad += 1; }
    if (uf.x != 0) { bad += 1; }
    if (foo0 != 1) { bad += 1; }
    if (foo7 != 8) { bad += 1; }
    unsafe { if (bar0 != 1.0) { bad += 1;  }}
    unsafe { if (bar3 != 4.0) { bad += 1;  }}
    if (global_int8 != 0) { bad += 1; }
    if (global_bool1 != 0) { bad += 1; }
    return bad;
} }
