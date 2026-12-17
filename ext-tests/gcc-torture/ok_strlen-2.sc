// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strlen-2.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the A(expr) macro (with __builtin_printf/__LINE__/
// c-note: #expr reporting, then __builtin_abort) is resolved by
// c-note: hand to if-not abort checks; the printf line report has
// c-note: no checker-visible effect. Volatile globals v0..v2
// c-note: become var globals copied to iv0.. locals inside
// c-note: unsafe at each test entry. Array-row arguments decay
// c-note: to (&row[0]) as ptr const c_char and &element forms to
// c-note: (&elem) as ptr const c_char, with +offsets inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const a_g: [2][3]c_char = [['1' as c_char, 0, 0], ['1' as c_char, '2' as c_char, 0]];
const b_g: [2][2][5]c_char = [[['1' as c_char, 0, 0, 0, 0], ['1' as c_char, '2' as c_char, 0, 0, 0]], [['1' as c_char, '2' as c_char, '3' as c_char, 0, 0], ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, 0]]];
var v0_g: i32 = 0;
var v1_g: i32 = 1;
var v2_g: i32 = 2;
var v3_g: i32 = 3;
var v4_g: i32 = 4;
var v5_g: i32 = 5;
var v6_g: i32 = 6;
var v7_g: i32 = 7;
fn test_array_ref_2_3() -> void {
    var iv0: i32 = 0;
    var iv1: i32 = 0;
    var iv2: i32 = 0;
    var iv3: i32 = 0;
    var iv4: i32 = 0;
    var iv5: i32 = 0;
    var iv6: i32 = 0;
    var iv7: i32 = 0;
    unsafe {
        iv0 = v0_g; iv1 = v1_g; iv2 = v2_g; iv3 = v3_g; iv4 = v4_g; iv5 = v5_g; iv6 = v6_g; iv7 = v7_g;
        if (strlen((&a_g[iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[1][iv0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][iv0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][2]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[iv1][iv2]) as ptr const c_char) != (0 as usize)) { abort(); }
        var i0: i32 = 0;
        var i1: i32 = i0 + 1;
        var i2: i32 = i1 + 1;
        if (strlen((&a_g[iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][i0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][iv0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][iv0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[iv1][i1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][i1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[iv1][i2]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[iv1][iv2]) as ptr const c_char) != (0 as usize)) { abort(); }
    }
}
fn test_array_off_2_3() -> void {
    var iv0: i32 = 0;
    var iv1: i32 = 0;
    var iv2: i32 = 0;
    var iv3: i32 = 0;
    var iv4: i32 = 0;
    var iv5: i32 = 0;
    var iv6: i32 = 0;
    var iv7: i32 = 0;
    unsafe {
        iv0 = v0_g; iv1 = v1_g; iv2 = v2_g; iv3 = v3_g; iv4 = v4_g; iv5 = v5_g; iv6 = v6_g; iv7 = v7_g;
        if (strlen(((&a_g[0][0]) as ptr const c_char) + 0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv0][0]) as ptr const c_char) + 0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + 0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[1][0]) as ptr const c_char) + iv0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + 0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + 1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + 2) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv2) != (0 as usize)) { abort(); }
        var i0: i32 = 0;
        var i1: i32 = i0 + 1;
        var i2: i32 = i1 + 1;
        if (strlen(((&a_g[i0][0]) as ptr const c_char) + i0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv0][0]) as ptr const c_char) + i0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + i0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[i1][0]) as ptr const c_char) + iv0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + i0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv0) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + i1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + i2) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[iv1][0]) as ptr const c_char) + iv2) != (0 as usize)) { abort(); }
    }
}
fn test_array_ref_2_2_5() -> void {
    var iv0: i32 = 0;
    var iv1: i32 = 0;
    var iv2: i32 = 0;
    var iv3: i32 = 0;
    var iv4: i32 = 0;
    var iv5: i32 = 0;
    var iv6: i32 = 0;
    var iv7: i32 = 0;
    unsafe {
        iv0 = v0_g; iv1 = v1_g; iv2 = v2_g; iv3 = v3_g; iv4 = v4_g; iv5 = v5_g; iv6 = v6_g; iv7 = v7_g;
        if (strlen((&b_g[0][iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv1][0][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&b_g[0][0][iv1]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&b_g[0][iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv0][0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[0][iv1][iv1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv1][0][iv1]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][0]) as ptr const c_char) != (4 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][1]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][2]) as ptr const c_char) != (2 as usize)) { abort(); }
        var i0: i32 = 0;
        var i1: i32 = i0 + 1;
        var i2: i32 = i1 + 1;
        if (strlen((&b_g[i0][iv0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][i0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][i0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][i0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][i0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][iv0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv1][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv1][i0][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&b_g[i0][i0][iv1]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv1][i0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv0][i0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][i0][iv0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv0][iv0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[i0][iv1][iv1]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&b_g[iv1][i0][iv1]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][i0]) as ptr const c_char) != (4 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][i1]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&b_g[iv1][iv1][i2]) as ptr const c_char) != (2 as usize)) { abort(); }
    }
}
fn test_array_off_2_2_5() -> void {
    var iv0: i32 = 0;
    var iv1: i32 = 0;
    var iv2: i32 = 0;
    var iv3: i32 = 0;
    var iv4: i32 = 0;
    var iv5: i32 = 0;
    var iv6: i32 = 0;
    var iv7: i32 = 0;
    unsafe {
        iv0 = v0_g; iv1 = v1_g; iv2 = v2_g; iv3 = v3_g; iv4 = v4_g; iv5 = v5_g; iv6 = v6_g; iv7 = v7_g;
        if (strlen(((&b_g[0][0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[0][0][0]) as ptr const c_char) + iv1) != (0 as usize)) { abort(); }
        if (strlen(((&b_g[0][iv1][0]) as ptr const c_char) + 0) != (2 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][0][0]) as ptr const c_char) + 0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][iv0][0]) as ptr const c_char) + 0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[0][iv1][0]) as ptr const c_char) + iv1) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][0][0]) as ptr const c_char) + iv1) != (2 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + 0) != (4 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + 1) != (3 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + 2) != (2 as usize)) { abort(); }
        var i0: i32 = 0;
        var i1: i32 = i0 + 1;
        var i2: i32 = i1 + 1;
        if (strlen(((&b_g[i0][i0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[i0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][i0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[i0][i0][0]) as ptr const c_char) + iv1) != (0 as usize)) { abort(); }
        if (strlen(((&b_g[i0][iv1][0]) as ptr const c_char) + i0) != (2 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][i0][0]) as ptr const c_char) + i0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[i0][iv0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][i0][0]) as ptr const c_char) + iv0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv0][iv0][0]) as ptr const c_char) + i0) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[i0][iv1][0]) as ptr const c_char) + iv1) != (1 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][i0][0]) as ptr const c_char) + iv1) != (2 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + i0) != (4 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + i1) != (3 as usize)) { abort(); }
        if (strlen(((&b_g[iv1][iv1][0]) as ptr const c_char) + i2) != (2 as usize)) { abort(); }
    }
}
fn main() -> i32 {
    test_array_ref_2_3();
    test_array_off_2_3();
    test_array_ref_2_2_5();
    test_array_off_2_2_5();
    return 0;
}
