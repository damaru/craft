// source: refs/rust/src/llvm-project/clang/test/Sema/designated-initializers.c
// tags: sema
// review: fixed E401 migration: 2 accesses to the var global `counter` wrapped in the statement form `unsafe { ... }`; refreshed the stale const-array/ptr claims in the c-note
// c-note: upstream is a 377-line -verify matrix: array designators and
// ranges (legal and out-of-bounds), struct/array field designators
// (unknown field, wrong-kind designator), override warnings, anonymous
// members, unions, string overwrites, void-struct fields and a bad
// const-char compound literal. Folded to representative stubs per the
// huge-matrix rule: each legal shape becomes a local built in code
// order (designators applied as assignments, so later overrides win,
// matching C semantics), every expected-error/warning case made
// well-formed keeping shape (negative/empty/out-of-bounds/range cases
// dropped to in-bounds indices, unknown fields z/a/b dropped, excess
// element in wobble2 dropped). A const array item is not lowerable
// (ISS-186), so file-scope arrays are var; item-level str globals fail so
// char arrays are [N] values inside fns; empty struct{} fields and
// enum-typed fields fail, so disklabel_ops.type and the nested
// anonymous/union shapes become plain i32/f32 fields; ptr fields and
// &expr initializers become i32 handles (every use of a `ptr` field needs
// `unsafe`, and an address-of initialiser has no constant form);
// doubles become f32 locals.
// Dimensions: complete_array_from_init is
// length 13 (sizeof/int check folded to the literal), iarray/range
// cases length 10, windows[] length 6 (3 designated + 1 positional +
// gaps), zz[] length 8. get8/counter keep the override-warning test
// shape: xs assignments run in order so b/c end as the last writes.
// main added; C has none.
struct point { x: f32, y: f32 }
struct rect { top_left: point, bottom_right: point }
struct X { a: i32, b: i32, c: i32 }
struct disklabel_ops { type_: i32, labelsize: i32 }
struct foo { arr0: i32, arr1: i32, arr2: i32, arr3: i32, arr4: i32, arr5: i32, arr6: i32, arr7: i32, arr8: i32, arr9: i32 }
var counter: i32 = 0;
fn get8() -> i32 { unsafe { counter += 1; } return 8; }
fn complete_array() -> i32 {
    var a: [13]i32 = [0, ..];
    a[0] = 1; a[1] = 2; a[10] = 5; a[11] = 1; a[12] = 2; a[5] = 2; a[6] = 6;
    return a[10] + a[5] + a[6];
}
fn iarray_case() -> i32 {
    var a: [10]i32 = [0, ..];
    a[0] = 1;
    var i: i32 = 1;
    while (i <= 5) { a[i] = 2; i += 1; }
    a[6] = 3; a[9] = 4;
    return a[0] + a[3] + a[6] + a[9];
}
fn iarray3_case() -> i32 {
    var a: [10]i32 = [0, ..];
    a[3] = 2; a[5] = 2; a[9] = 2;
    return a[3] + a[9];
}
fn points() -> i32 {
    var p1: point = point { x: 2.0, y: 1.0 };
    var arr: [10]i32 = [0, ..];
    var s: i32 = 0;
    s += (arr[0] as i32);
    return (p1.x as i32) + (p1.y as i32) + s;
}
fn rects() -> i32 {
    var w: rect = rect { top_left: point { x: 1.0, y: 0.0 }, bottom_right: point { x: 0.0, y: 0.0 } };
    var wins: [6]i32 = [0, ..];
    wins[2] = 11; wins[3] = 12; wins[4] = 13;
    return (w.top_left.x as i32) + wins[2] + wins[3];
}
fn xs_case() -> i32 {
    var xs0: X = X { a: 1, b: 2, c: 0 };
    xs0.c = 3;
    var xs1: X = X { a: 4, b: 5, c: 6 };
    xs1.b = get8();
    xs0.b = 8;
    unsafe { return xs0.c + xs1.b + xs0.b + counter; }
}
fn misc() -> i32 {
    var ops: disklabel_ops = disklabel_ops { type_: 0, labelsize: 8 };
    var f1: foo = foo { arr0: 0, arr1: 2, arr2: 4, arr3: 0, arr4: 0, arr5: 0, arr6: 0, arr7: 0, arr8: 0, arr9: 0 };
    var bw0: i32 = 5;
    var bw1: i32 = 2;
    var a0: i32 = 0;
    var crazy: i32 = 1;
    return ops.labelsize + f1.arr1 + f1.arr2 + bw0 + bw1 + a0 + crazy;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (complete_array() != 13) { bad += 1; }
    if (iarray_case() != 10) { bad += 1; }
    if (iarray3_case() != 4) { bad += 1; }
    if (points() != 3) { bad += 1; }
    if (rects() != 24) { bad += 1; }
    if (xs_case() != 20) { bad += 1; }
    if (misc() != 22) { bad += 1; }
    return bad;
}
