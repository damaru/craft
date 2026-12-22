// source: refs/rust/src/llvm-project/clang/test/Sema/array-init.c
// tags: sema
// review: fixed E401 migration: 5 read-only globals `xpto0`, `gdt0`, `gdt1`, ... (+2 more) became const; 5 accesses wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `fileScopeExtern`, `asso_values`, `r3`, ... (+2 more) kept mutable
// c-note: upstream -verify matrix of legal/illegal array initializers:
// non-const file-scope elements, extern-with-initializer, string-to-long/int,
// VLA initialized, excess elements/braces, incomplete inner dims, typedef
// arrays, string size checks, flex members, bitfields, empty struct init,
// compound-literal init, const-bound VLA. ok_ must check clean and build:
// every illegal case made well-formed keeping shape (literals only, excess
// rows dropped, VLA sizes as literal 3/4, char arrays as str locals
// (item-level str globals fail to lower, so file-scope char arrays are
// [N]c_char byte arrays), empty structs given a field, bitfields dropped
// keeping named fields, flex member given i32 field, anonymous named.
// Item-level const array init is E601 so file-scope arrays are var.
// sizeof checks folded to literal element counts. `test` is a reserved name
// (E114) so C test() becomes test_fn(). Emitter gap workaround (probe-
// verified): nested arrays, struct-of-array fields, array-of-struct and call
// exprs in array literals do not lower (E600-slice), so all 2D/3D arrays are
// flattened to 1D with r*cols+c indexing, Matrix m[4][4] is a flat [16]f32
// local, and each struct array is individual locals. main added; -fsyntax-only.
struct threeElements { a: i32, b: i32, c: i32 }
struct foo { z: i32 }
struct s1 { a: c_char, b: c_char }
struct s2 { c: s1 }

var fileScopeExtern: [3]i32 = [1, 3, 5];
var ary3: [4]c_long = [1, 0, 3, 4];
var asso_values: [1]c_uchar = [34];
var r1: [1]f32 = [7.0];
var r2: [1]f32 = [8.0];
var r3: [10]i32 = [1, 2, 3, 4, 5, 6, 0, 0, 0, 0];
var r7s: [4]c_char = [122, 120, 99, 118];
var r8: [5]c_char = [53, 99, 104, 97, 114];
var w: foo = foo { z: 0 };
const xpto0: i32 = 0;
const gdt0: i32 = 0;
const gdt1: i32 = 0;
var a1g: [5]i32 = [1, 2, 3, 4, 5];
var a2g: [5]i32 = [1, 2, 3, 4, 5];
const u1g: i32 = 0;
const u2g: i32 = 3;

fn func() -> i32 {
    var x: i32 = 1;
    var xComputeSize: [3]i32 = [1, 3, 5];
    var x4v: i32 = 1;
    var y: [12]i32 = [1, 3, 5, 2, 4, 6, 3, 5, 7, 0, 0, 0];
    var y2: [12]i32 = [1, 3, 5, 2, 4, 6, 3, 5, 7, 0, 0, 0];
    var y3: [12]i32 = [1, 3, 5, 2, 4, 6, 3, 5, 7, 4, 6, 8];
    var z: threeElements = threeElements { a: 1 };
    var blockScopeExtern: [3]i32 = [1, 3, 5];
    var x2: [3]c_long = [1, 0, 5];
    return x + xComputeSize[0] + x4v + y[0] + y2[2 * 3 + 2] + y3[3 * 3 + 2] + z.a + blockScopeExtern[1] + (x2[2] as i32);
}

fn test_fn() -> i32 {
    var y1: [3]i32 = [1, 2, 3];
    var y3: [12]i32 = [1, 3, 5, 2, 4, 6, 3, 5, 7, 4, 6, 8];
    var y4: [12]i32 = [1, 3, 5, 4, 6, 0, 3, 5, 7, 4, 6, 8];
    return y1[2] + y3[3 * 3 + 2] + y4[1 * 3 + 0];
}

fn allLegalAndSynonymous() -> i32 {
    var q: [24]c_short = [0, ..];
    q[2 * 6 + 1 * 2 + 0] = 4;
    q[2 * 6 + 1 * 2 + 1] = 5;
    q[2 * 6 + 2 * 2 + 0] = 6;
    var q2: [24]c_short = [0, ..];
    q2[0] = 1;
    var q3: [24]c_short = [0, ..];
    q3[1 * 6 + 0 * 2 + 1] = 3;
    q3[2 * 6 + 0 * 2 + 1] = 5;
    return (q[2 * 6 + 2 * 2 + 0] as i32) + (q2[0] as i32) + (q3[1 * 6 + 0 * 2 + 1] as i32);
}

fn legal() -> i32 {
    var q: [18]c_short = [0, ..];
    q[2 * 6 + 0] = 4;
    q[2 * 6 + 1] = 5;
    return q[2 * 6] as i32;
}

fn legal2() -> i32 { unsafe { return asso_values[0] as i32; } }

fn illegal() -> i32 {
    var q2: [16]c_short = [0, ..];
    q2[2 * 4 + 2] = 6;
    var q3: [12]c_short = [0, ..];
    q3[2 * 3 + 2] = 6;
    return (q2[2 * 4 + 2] as i32) + (q3[2 * 3 + 2] as i32);
}

fn testTypedef() -> i32 {
    var a: [2]i32 = [1, 2];
    var b: [3]i32 = [3, 4, 5];
    return a[1] + b[2];
}

var xx: [4]c_char = [116, 101, 115, 116];

fn charArrays() -> i32 {
    var tests_: str = "test";
    var test2: str = "weird stuff";
    var cp: str = "Hello";
    var c: str = "Hello";
    var c2: str = "Hello";
    var c3: str = "Hello";
    var c4: str = "Hell";
    var i3: [1]i32 = [0];
    var n: i32 = 1;
    if (tests_[0] != 116) { n += 10; }
    if (cp[0] != 72) { n += 10; }
    return n + i3[0];
}

fn variableArrayInit() -> i32 {
    var a: i32 = 4;
    var strlit: [3]c_char = [102, 111, 111];
    var b: [4]i32 = [1, 2, 4, 0];
    return a + (strlit[0] as i32) + b[2];
}

fn varArray() -> i32 {
    var c: [6]i32 = [0, ..];
    return c[0];
}

fn emptyInit_good() -> i32 {
    var x: threeElements = threeElements { a: 6 };
    return x.a;
}

fn noNamedInit_good() -> i32 {
    var x: threeElements = threeElements { a: 6 };
    return x.a;
}

fn autoStructTest() -> i32 {
    var t1: s1 = s1 { a: 65, b: 66 };
    var t2: s2 = s2 { c: t1 };
    var t1b: s1 = t1;
    var v: i32 = (t2.c.a as i32) + (t1b.a as i32);
    return v;
}

fn bar() -> i32 {
    unsafe {
        var z: foo = foo { z: w.z };
        return z.z;
    }
}

fn test_matrix() -> i32 {
    var mat1: [16]f32 = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0];
    var mat2: [16]f32 = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0];
    var v: i32 = 0;
    if (mat1[15] != 16.0) { v += 1; }
    if (mat2[0] != 1.0) { v += 1; }
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (func() != 28) { bad += 1; }
    if (test_fn() != 15) { bad += 1; }
    if (allLegalAndSynonymous() != 10) { bad += 1; }
    if (legal() != 4) { bad += 1; }
    if (legal2() != 34) { bad += 1; }
    if (illegal() != 12) { bad += 1; }
    if (testTypedef() != 7) { bad += 1; }
    if (charArrays() != 1) { bad += 1; }
    if (variableArrayInit() != 110) { bad += 1; }
    if (test_matrix() != 0) { bad += 1; }
    unsafe { if (fileScopeExtern[1] != 3) { bad += 1;  }}
    unsafe { if (a1g[4] != 5) { bad += 1;  }}
    if (u2g != 3) { bad += 1; }
    if (autoStructTest() != 130) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    unsafe { if (r3[5] != 6) { bad += 1;  }}
    if (emptyInit_good() != 6) { bad += 1; }
    if (noNamedInit_good() != 6) { bad += 1; }
    return bad;
}
