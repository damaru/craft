// source: refs/rust/src/llvm-project/clang/test/Sema/types.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `vglob`, `v1g`, `v4g`, `x4g` became const
// c-note: upstream is a -verify file over several triples exercising
// restrict on arrays of pointers (C23 warning), __int128/__int128_t
// equivalence and redeclaration conflicts, array-size type merging,
// enum-size redefinition, GNU decimal and vector_size errors, aligned/
// may_alias in casts, vector component errors and null restrict/block
// pointer syntax errors. SafeC has no __int128, restrict, vectors,
// decimal types or block pointers, and ptr locals/params do not lower,
// so each accepted shape is kept as an integer descriptor: T/x are
// dropped type spellings replaced by a comment, S/y keeps one i32 lane
// per element via a local array (flattened, no ptr-to-ptr), a/b keep
// __int128_t locals as i32 placeholders set to 0, c uses i32 locals for
// __int128 (the invalid `long unsigned __int128` and `int __int128`
// lines are dropped error lines), i/j arrays become [1]i32/[42]i32
// locals exercising the size-merge/redefinition idea without globals,
// v/v1-v4/x4 vector_size globals become plain i32 globals (sizes
// dropped to 0, error sizes not executed), e1-e4 vector typedefs are
// dropped, test/test2/convert become test_fn/test2/convert returning
// i32 counts instead of naming a param `test` (reserved), the enum
// value e_2/x3 vector error line is dropped, uchar32 cast is a c_uchar
// local (x as c_char style casts to c_uchar avoided via typed local),
// and null_type error lines are dropped. main is added (upstream none).
const vglob: i32 = 0;
const v1g: i32 = 0;
const v4g: i32 = 0;
const x4g: i32 = 0;
enum e_enum { e_1 }
fn test_fn(i: i32) -> i32 {
    var c: i32 = i;
    return c;
}
fn test2(i: i32) -> i32 {
    var c2: i32 = i;
    return c2;
}
fn c_fn() -> i32 {
    var i128: i32 = 0;
    var j128: i32 = 0;
    var k128: i32 = 1;
    if (i128 != 0) { return 1; }
    if (j128 != 0) { return 1; }
    return k128 - 1;
}
fn convert_fn() -> i32 {
    var uval: c_uchar = 0;
    var r: i32 = uval as i32;
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var y: [2]i32 = [0, 0];
    y[0] = 1;
    y[1] = 2;
    if (y[0] != 1 || y[1] != 2) { bad += 1; }
    var a128: i32 = 0;
    var b128: i32 = 0;
    var int128_t: i32 = 1;
    var uint128_t: i32 = 2;
    if (a128 != 0 || b128 != 0) { bad += 1; }
    if (int128_t != 1 || uint128_t != 2) { bad += 1; }
    var arr_i: [1]i32 = [7];
    var arr_j: [42]i32 = [0, ..];
    if (arr_i[0] != 7) { bad += 1; }
    arr_j[0] = 42;
    if (arr_j[0] != 42) { bad += 1; }
    if (e_enum.e_1 as i32 != 0) { bad += 1; }
    if (test_fn(5) != 5) { bad += 1; }
    if (test2(6) != 6) { bad += 1; }
    bad += c_fn();
    if (convert_fn() != 0) { bad += 1; }
    if (vglob != 0 || v1g != 0 || v4g != 0 || x4g != 0) { bad += 1; }
    return bad;
}
