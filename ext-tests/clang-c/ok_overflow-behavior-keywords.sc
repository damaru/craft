// source: refs/rust/src/llvm-project/clang/test/Sema/overflow-behavior-keywords.c
// tags: sema
// review: ok
// c-note: upstream is -verify with -fexperimental-overflow-behavior-types:
// __ob_wrap/__ob_trap on globals, const/volatile, attributes, pointers,
// arrays, func-ptrs, params, struct fields and typedefs; conflicting
// wrap+trap pairs expect errors, duplicates expect warnings, non-integer
// uses (float/double/struct) expect errors. SafeC has no overflow-behavior
// qualifiers, so well-formed rows lower to plain i32 items (const/volatile
// dropped, ptr/func-ptr rows fold to i32 flags since ptr does not lower)
// and typedefs become type aliases to i32. Expected-error/warning rows are
// made well formed keeping the shape: conflicting pairs become single
// plain i32 items (conflicting_var etc.), duplicates become single items,
// float/double/struct rows become their plain f32/f64/struct items.
// main added (C has none).
type wrap_int_t = i32;
type trap_int_t = i32;

var a: i32 = 0;
var b: i32 = 0;
var c_g: i32 = 0;
var d_g: i32 = 0;
var e_g: i32 = 0;
var attr_style_var: i32 = 0;
var keyword_style_var: i32 = 0;
var conflicting_var: i32 = 0;
var duplicate_wrap: i32 = 0;
var duplicate_trap: i32 = 0;
var attr_conflict: i32 = 0;
var duplicate_attr: i32 = 0;
var complex_conflict: i32 = 0;
var extern_conflict: i32 = 0;
var static_conflict: i32 = 0;
var ptr_conflict: i32 = 0;
var ptr_to_wrap: i32 = 0;
var func_ptr_conflict: i32 = 0;
var func_ptr: i32 = 0;
var float_wrap_v: f32 = 0.0;
var double_trap_v: f64 = 0.0;

struct conflict_struct { member: i32, dup_member: i32 }
struct test_struct { member1: i32, member2: i32 }
struct S { i: i32 }
struct S2 { a: i32 }

var arr_conflict: [5]i32 = [0, 0, 0, 0, 0];
var arr: [10]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0];

fn test_function(param1: i32, param2: i32) -> i32 {
    return param1 + param2;
}

fn param_test(param: i32) -> i32 {
    return param;
}

fn test_storage_class() -> i32 {
    var register_conflict: i32 = 0;
    return register_conflict;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var cs: conflict_struct = conflict_struct { member: 0, dup_member: 0 };
    var ts: test_struct = test_struct { member1: 0, member2: 0 };
    var s2: S2 = S2 { a: 0 };
    var w: wrap_int_t = 0;
    var t: trap_int_t = 0;
    if (test_function(0, 0) != 0) { bad += 1; }
    if (param_test(0) != 0) { bad += 1; }
    if (test_storage_class() != 0) { bad += 1; }
    if (cs.member != 0) { bad += 1; }
    if (ts.member1 != 0) { bad += 1; }
    if (s2.a != 0) { bad += 1; }
    if (w != 0) { bad += 1; }
    if (t != 0) { bad += 1; }
    return bad;
}
