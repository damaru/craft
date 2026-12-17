// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strlen-3.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the A(expr) macro (with __builtin_printf/__LINE__/
// c-note: #expr reporting, then __builtin_abort) is resolved by
// c-note: hand to if-not abort checks; the printf line report has
// c-note: no checker-visible effect. Volatile globals v0..v7
// c-note: become var globals copied to iv0.. locals inside
// c-note: unsafe at test entry. Array-row arguments decay to
// c-note: (&row[0]) as ptr const c_char and &element forms (with
// c-note: +offsets) to (&elem) as ptr const c_char plus the
// c-note: offset, inside unsafe. Embedded-NUL strings are spelled
// c-note: out as c_char arrays zero-padded to 9.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const a_g: [2][3][9]c_char = [[['1' as c_char, 0, 0, 0, 0, 0, 0, 0, 0], ['1' as c_char, 0, '2' as c_char, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0]], [['1' as c_char, '2' as c_char, 0, '3' as c_char, 0, 0, 0, 0, 0], ['1' as c_char, '2' as c_char, '3' as c_char, 0, '4' as c_char, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0]]];
var v0_g: i32 = 0;
var v1_g: i32 = 1;
var v2_g: i32 = 2;
var v3_g: i32 = 3;
var v4_g: i32 = 4;
var v5_g: i32 = 5;
var v6_g: i32 = 6;
var v7_g: i32 = 7;
fn test_array_ref() -> void {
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
        var i0: i32 = 0;
        var i1: i32 = i0 + 1;
        var i2: i32 = i1 + 1;
        var i3: i32 = i2 + 1;
        var i4: i32 = i3 + 1;
        var i5: i32 = i4 + 1;
        var i6: i32 = i5 + 1;
        var i7: i32 = i6 + 1;
        if (strlen((&a_g[0][0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[0][1][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[1][0][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[1][1][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&a_g[0][0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[0][1][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[1][0][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[1][1][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen(((&a_g[0][0][0]) as ptr const c_char) + 1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[0][1][0]) as ptr const c_char) + 1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[0][1][0]) as ptr const c_char) + 2) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[0][1][0]) as ptr const c_char) + 3) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[0][1][0]) as ptr const c_char) + 7) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[1][0][0]) as ptr const c_char) + 1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[1][1][0]) as ptr const c_char) + 1) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[1][1][0]) as ptr const c_char) + 2) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[1][1][0]) as ptr const c_char) + 7) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i0][i0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i1][i0][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&a_g[i0][i0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i1]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i2]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i3]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i3]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i1][i0][i0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i1]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i2]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i3]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i4]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i5]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i6]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i7]) as ptr const c_char) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i0][i0]) as ptr const c_char) + i1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i1][i0]) as ptr const c_char) + i1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i1][i0]) as ptr const c_char) + i7) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i0][i0]) as ptr const c_char) + i1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i1) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i2) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i3) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i4) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i5) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i6) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + i7) != (0 as usize)) { abort(); }
        if (strlen((&a_g[i0][i0][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i1][i0][0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen((&a_g[i0][i0][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i0][i1][i0]) as ptr const c_char) != (1 as usize)) { abort(); }
        if (strlen((&a_g[i1][i0][i0]) as ptr const c_char) != (2 as usize)) { abort(); }
        if (strlen((&a_g[i1][i1][i0]) as ptr const c_char) != (3 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i0][i0]) as ptr const c_char) + iv1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i0][i0]) as ptr const c_char) + iv2) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i0][i0]) as ptr const c_char) + iv7) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i1][i0]) as ptr const c_char) + iv1) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i1][i0]) as ptr const c_char) + iv2) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i0][i1][i0]) as ptr const c_char) + iv3) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i0][i0]) as ptr const c_char) + iv1) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv1) != (2 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv2) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv3) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv4) != (1 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv5) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv6) != (0 as usize)) { abort(); }
        if (strlen(((&a_g[i1][i1][i0]) as ptr const c_char) + iv7) != (0 as usize)) { abort(); }
    }
}
fn main() -> i32 {
    test_array_ref();
    return 0;
}
