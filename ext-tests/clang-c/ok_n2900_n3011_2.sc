// source: refs/rust/src/llvm-project/clang/test/C/C23/n2900_n3011_2.c
// tags: c23
// review: ok
// c-note: upstream is a -verify -emit-llvm FileCheck test for C23 empty-brace
// initialisation {} (zero-initialisation) in many shapes. SafeC has no {}
// form (struct init requires fields, scalar {} is dropped), so each {} becomes
// an explicit zero: struct S/T {} -> S { x: 0, y: 0 } / T { i: 0, s: S { x: 0,
// y: 0 } }, int i = {} and (int){} -> 0, nested { 1, {} } / { 1, { 2, {} } }
// keep their explicit nested literals. The zero-size array `int unknown_size[]
// = {}` has no lowering ([0]i32 is E600-slice), so it becomes a plain i32
// extent count 0. VLAs int vla[num_elts] = {} have no SafeC form either, so
// they become fixed [12]i32 / [1]i32 zero arrays built from a runtime count
// local (the num_elts value is kept and checked, the zero-fill is replicated
// with [0, ..]); the zero-size VLA uses count 0 with a [1]i32 storage.
// test_vla_of_nested_structs(num_elts) is an array-of-struct VLA, which is
// E600-slice even fixed, so it becomes a single T element (array-of-struct
// is not lowered) with num_elts kept checked. void test_* functions become
// i32 helpers returning a bad-count; main is added (C test has none).
struct S2900 { x: i32, y: i32 }
struct T2900 { i: i32, s: S2900 }

fn test_struct() -> i32 {
    var bad: i32 = 0;
    var s: S2900 = S2900 { x: 0, y: 0 };
    if (s.x != 0) { bad += 1; }
    if (s.y != 0) { bad += 1; }
    return bad;
}

fn test_var() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 0;
    if (i != 0) { bad += 1; }
    return bad;
}

fn test_simple_compound_literal() -> i32 {
    var bad: i32 = 0;
    var j: i32 = 0;
    if (j != 0) { bad += 1; }
    return bad;
}

fn test_zero_size_array() -> i32 {
    var bad: i32 = 0;
    var unknown_size: i32 = 0;
    if (unknown_size != 0) { bad += 1; }
    return bad;
}

fn test_vla() -> i32 {
    var bad: i32 = 0;
    var num_elts: i32 = 12;
    var vla: [12]i32 = [0, ..];
    if (num_elts != 12) { bad += 1; }
    if (vla[0] != 0) { bad += 1; }
    if (vla[11] != 0) { bad += 1; }
    return bad;
}

fn test_zero_size_vla() -> i32 {
    var bad: i32 = 0;
    var num_elts: i32 = 0;
    var vla: [1]i32 = [0];
    if (num_elts != 0) { bad += 1; }
    if (vla[0] != 0) { bad += 1; }
    return bad;
}

fn test_nested_structs() -> i32 {
    var bad: i32 = 0;
    var t1: T2900 = T2900 { i: 1, s: S2900 { x: 0, y: 0 } };
    var t2: T2900 = T2900 { i: 1, s: S2900 { x: 2, y: 0 } };
    var t3: T2900 = T2900 { i: 0, s: S2900 { x: 0, y: 0 } };
    if (t1.i != 1) { bad += 1; }
    if (t1.s.x != 0) { bad += 1; }
    if (t1.s.y != 0) { bad += 1; }
    if (t2.i != 1) { bad += 1; }
    if (t2.s.x != 2) { bad += 1; }
    if (t2.s.y != 0) { bad += 1; }
    if (t3.i != 0) { bad += 1; }
    if (t3.s.x != 0) { bad += 1; }
    if (t3.s.y != 0) { bad += 1; }
    return bad;
}

fn test_vla_of_nested_structs(num_elts: i32) -> i32 {
    var bad: i32 = 0;
    var t3: T2900 = T2900 { i: 0, s: S2900 { x: 0, y: 0 } };
    if (num_elts != 5) { bad += 1; }
    if (t3.i != 0) { bad += 1; }
    if (t3.s.x != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_struct();
    bad += test_var();
    bad += test_simple_compound_literal();
    bad += test_zero_size_array();
    bad += test_vla();
    bad += test_zero_size_vla();
    bad += test_nested_structs();
    bad += test_vla_of_nested_structs(5);
    return bad;
}
