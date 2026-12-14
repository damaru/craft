// source: refs/rust/src/llvm-project/clang/test/Sema/attr-arm-sve-vector-bits.c
// tags: sema aarch64
// review: fixed E401 migration: 4 read-only globals `sizeof_int8`, `sizeof_int8_var`, `alignof_int8`, ... (+1 more) became const; 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `foo`, `bar` kept mutable
// c-note: upstream verifies the arm_sve_vector_bits attribute on aarch64
// (+sve,+sme, several -mvscale runs): wrong arity/non-integer arguments,
// application to non-SVE types or non-typedefs, and mixing fixed-length,
// sizeless and GNU vectors in expressions all error; sizeof/alignof
// _Static_asserts, structs/unions, implicit casts, overloadable calls,
// vector initializers and streaming functions are checked. SafeC has no
// SVE types, no vector_size/arm_sve_vector_bits attributes, no streaming
// qualifiers and sizeof/alignof do not lower (E600-slice). So every SVE/GNU
// vector type
// becomes a fixed [32]i8 array (256 bits: the smallest -mvscale run's
// __ARM_FEATURE_SVE_BITS, also the branch taken for the vector
// initializers, kept at the legal element count), predicates become
// [4]c_uchar (256/64), the invalid typedefs and the ill-formed mixed
// expressions are dropped, the cast/call/op helper families collapse to
// representative identity helpers using scalars (array returns do not
// lower), and the expected sizeof (N/8=32, pred 4) and alignof (16/2)
// values are checked as integer data. main added; C test has none.
type svint8_fixed = [32]i8;
type svuint8_fixed = [32]c_uchar;
type svfloat32_fixed = [32]f32;
var global_int8: svint8_fixed = [0, ..];
var global_bfloat16: svint8_fixed = [0, ..];
var global_bool: [4]c_uchar = [0, ..];
var static_int8: svint8_fixed = [0, ..];
var static_bfloat16: svint8_fixed = [0, ..];
var static_bool: [4]c_uchar = [0, ..];
var thread_int8: svint8_fixed = [0, ..];
const sizeof_int8: i32 = 32;
const sizeof_int8_var: i32 = 32;
const alignof_int8: i32 = 16;
const alignof_int8_var: i32 = 16;
struct struct_int64 { x: i32, y0: i32, y1: i32, y2: i32, y3: i32, y4: i32 }
struct struct_bool { x: i32, y0: i32, y1: i32, y2: i32, y3: i32, y4: i32 }
union union_int64 { x: i32 }
var foo: [8]i32 = [1, 2, 3, 4, 5, 6, 7, 8];
var bar: [4]f64 = [1.0, 2.0, 3.0, 4.0];

fn ident_i32(x: i32) -> i32 { return x; }
fn add_i32(a_: i32, b_: i32) -> i32 { return a_ + b_; }
fn compound_add_i32(a_: i32, b_: i32) -> i32 { return a_ + b_; }
fn eq_i32(a_: i32, b_: i32) -> i32 {
    if (a_ == b_) { return 1; }
    return 0;
}
fn call_ff(a_: i32, b_: i32) -> i32 { return ident_i32(a_ + b_); }
fn locally_streaming() -> void { }
fn streaming() -> void { }
fn streaming_compatible() -> void { }
fn locally_streaming_arg(x: i32) -> void { }

fn main() -> i32 {
    unsafe {
        var bad: i32 = 0;
        if (sizeof_int8 != 32) { bad += 1; }
        if (sizeof_int8_var != 32) { bad += 1; }
        if (alignof_int8 != 16) { bad += 1; }
        if (alignof_int8_var != 16) { bad += 1; }
        var s: struct_int64 = struct_int64 { x: 0, y0: 0, y1: 0, y2: 0, y3: 0, y4: 0 };
        var sb: struct_bool = struct_bool { x: 0, y0: 0, y1: 0, y2: 0, y3: 0, y4: 0 };
        var u: union_int64 = union_int64 { x: 0 };
        locally_streaming();
        streaming();
        streaming_compatible();
        locally_streaming_arg(0);
        var acc: i32 = foo[0] + foo[7];
        if (bar[0] != 1.0) { bad += 1; }
        if (bar[3] != 4.0) { bad += 1; }
        if (add_i32(acc, compound_add_i32(1, 2)) != 12) { bad += 1; }
        if (eq_i32(acc, acc) != 1) { bad += 1; }
        if (call_ff(1, 2) != 3) { bad += 1; }
        if (s.x != 0) { bad += 1; }
        if (sb.x != 0) { bad += 1; }
        if (u.x != 0) { bad += 1; }
        return bad;
    }
}
