// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memchr-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the A(expr) assertion macro is resolved by hand to the
// c-note: expect_null / expect_nonnull / expect_eq helpers below,
// c-note: which abort on failure (the __builtin_printf line report,
// c-note: __LINE__ and #stringification have no SafeC counterpart and
// c-note: no checker-visible effect); every sizeof(expr) is folded to
// c-note: the byte count of the named object type (sizeof(c_char) is
// c-note: 1, sizeof(s4) is 4, sizeof(s5_3) is 15, sizeof ws4 is 20),
// c-note: avoiding the E601 typeof form; the volatile v0..v4 become
// c-note: const i32 with the same values (volatile only stopped the C
// c-note: optimiser folding these memchr calls); wchar_t is i32
// c-note: (32-bit on this target, the #if 4 == __WCHAR_WIDTH__ branch
// c-note: with its little-endian sub-branch), wide literals become
// c-note: i32 lists and wide-char pointers are offset in bytes;
// c-note: &s1 / &s1[0] / s1 all share the &s1[0] base pointer.
extern "C" {
    fn abort() -> void;
    fn memchr(s: ptr const void, c: c_int, n: usize) -> ptr void;
}
fn expect_null(p: ptr const void, n: i32) -> void {
    if (memchr(p, 0 as c_int, n as usize) != null) {
        abort();
    }
}
fn expect_nonnull(p: ptr const void, n: i32) -> void {
    if (memchr(p, 0 as c_int, n as usize) == null) {
        abort();
    }
}
fn expect_eq(p: ptr const void, n: i32, exp: ptr void) -> void {
    if (memchr(p, 0 as c_int, n as usize) != exp) {
        abort();
    }
}
fn c_void(p: ptr const c_char) -> ptr const void {
    var r: ptr const void = null;
    unsafe {
        r = p as ptr const void;
    }
    return r;
}
fn c_add(p: ptr const c_char, off: i32) -> ptr const void {
    var r: ptr const void = null;
    unsafe {
        r = (p + (off as usize)) as ptr const void;
    }
    return r;
}
fn c_addv(p: ptr const c_char, off: i32) -> ptr void {
    var r: ptr void = null;
    unsafe {
        r = (p + (off as usize)) as ptr void;
    }
    return r;
}
fn w_void(p: ptr const i32) -> ptr const void {
    var r: ptr const void = null;
    unsafe {
        r = p as ptr const void;
    }
    return r;
}
fn w_add(p: ptr const i32, off: i32) -> ptr const void {
    var pc: ptr const c_char = null;
    var r: ptr const void = null;
    unsafe {
        pc = p as ptr const c_char;
        r = (pc + (off as usize)) as ptr const void;
    }
    return r;
}
const c: c_char = '1' as c_char;
const s1: [1]c_char = ['1' as c_char];
const s4: [4]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char];
const s4_2: [2][4]c_char = [['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char], ['5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char]];
const s5_3: [3][5]c_char = [['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char], ['6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, 0], ['0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char]];
const empty_arr: [1]c_char = [0];
const v0: i32 = 0;
const v1: i32 = 1;
const v2: i32 = 2;
const v3: i32 = 3;
const v4: i32 = 3;
const wc: i32 = 49;
const ws1: [2]i32 = [49, 0];
const ws4: [5]i32 = [0x00123456, 0x12005678, 0x12340078, 0x12345600, 0];
const empty_w: [1]i32 = [0];
const lit_w: [1]i32 = [0x12345678];
fn test_narrow() -> void {
    var i0: i32 = 0;
    var i1: i32 = i0 + 1;
    var i2: i32 = i1 + 1;
    var i3: i32 = i2 + 1;
    var i4: i32 = i3 + 1;
    var b_empty: ptr const c_char = (&empty_arr[0]) as ptr const c_char;
    var b_c: ptr const c_char = (&c) as ptr const c_char;
    var b_s1: ptr const c_char = (&s1[0]) as ptr const c_char;
    var b_s4: ptr const c_char = (&s4[0]) as ptr const c_char;
    var b_s42: ptr const c_char = (&s4_2[0][0]) as ptr const c_char;
    var b_s5: ptr const c_char = (&s5_3[0][0]) as ptr const c_char;
    expect_null(c_add(b_empty, 1), 0);
    expect_null(c_void(b_c), 1);
    expect_null(c_add(b_c, 1), 1 - 1);
    expect_null(c_add(b_c, i1), 1 - i1);
    expect_null(c_add(b_c, v1), 1 - v1);
    expect_null(c_void(b_s1), 1);
    expect_null(c_add(b_s1, 1), 1 - 1);
    expect_null(c_add(b_s1, i1), 1 - i1);
    expect_null(c_add(b_s1, v1), 1 - v1);
    expect_null(c_void(b_s1), 1);
    expect_null(c_add(b_s1, 1), 1 - 1);
    expect_null(c_add(b_s1, i1), 1 - i1);
    expect_null(c_add(b_s1, v1), 1 - v1);
    expect_null(c_void(b_s1), 1);
    expect_null(c_add(b_s1, 1), 1 - 1);
    expect_null(c_add(b_s1, i1), 1 - i1);
    expect_null(c_add(b_s1, v1), 1 - v1);
    expect_null(c_void(b_s1), 1);
    expect_null(c_add(b_s1, 1), 1 - 1);
    expect_null(c_add(b_s1, i1), 1 - i1);
    expect_null(c_add(b_s1, v1), 1 - v1);
    expect_null(c_void(b_s1), 1);
    expect_null(c_add(b_s1, 1), 1 - 1);
    expect_null(c_add(b_s1, i1), 1 - i1);
    expect_null(c_add(b_s1, v1), 1 - v1);
    expect_null(c_add(b_s4, i0), 4 - i0);
    expect_null(c_add(b_s4, i1), 4 - i1);
    expect_null(c_add(b_s4, i2), 4 - i2);
    expect_null(c_add(b_s4, i3), 4 - i3);
    expect_null(c_add(b_s4, i4), 4 - i4);
    expect_null(c_add(b_s4, v0), 4 - v0);
    expect_null(c_add(b_s4, v1), 4 - v1);
    expect_null(c_add(b_s4, v2), 4 - v2);
    expect_null(c_add(b_s4, v3), 4 - v3);
    expect_null(c_add(b_s4, v4), 4 - v4);
    expect_null(c_void(b_s42), 16);
    expect_null(c_void(b_s42), 4);
    expect_null(c_add(b_s42, 4), 4);
    expect_null(c_add(b_s42, 1), 4 - 1);
    expect_null(c_add(b_s42, 4 + 2), 4 - 2);
    expect_null(c_add(b_s42, 4 + 3), 4 - 3);
    expect_null(c_void(b_s42), 4);
    expect_null(c_add(b_s42, 1), 4 - 1);
    expect_nonnull(c_void(b_empty), 1);
    expect_eq(c_void(b_s5), 15, c_addv(b_s5, 9));
    expect_eq(c_add(b_s5, i0), 15 - i0, c_addv(b_s5, 9));
    expect_eq(c_add(b_s5, i1), 15 - i1, c_addv(b_s5, 9));
    expect_eq(c_add(b_s5, i2), 15 - i2, c_addv(b_s5, 9));
    expect_eq(c_add(b_s5, i4), 15 - i4, c_addv(b_s5, 9));
    expect_eq(c_add(b_s5, 5 + i0), 5 - i0, c_addv(b_s5, 9));
}
fn test_wide() -> void {
    var bw_empty: ptr const i32 = (&empty_w[0]) as ptr const i32;
    var bw_wc: ptr const i32 = (&wc) as ptr const i32;
    var bw_lit: ptr const i32 = (&lit_w[0]) as ptr const i32;
    var bw_ws1: ptr const i32 = (&ws1[0]) as ptr const i32;
    var bw_ws4: ptr const i32 = (&ws4[0]) as ptr const i32;
    var pws1: ptr const c_char = null;
    var pws4: ptr const c_char = null;
    var nb: i32 = 20;
    var nwb: i32 = 4;
    unsafe {
        pws1 = bw_ws1 as ptr const c_char;
        pws4 = bw_ws4 as ptr const c_char;
    }
    expect_null(w_add(bw_empty, 4), 0);
    expect_null(w_add(bw_wc, 4), 0);
    expect_null(w_void(bw_lit), 4);
    expect_eq(w_void(bw_ws1), 8, c_addv(pws1, 1));
    expect_eq(w_void(bw_ws4), nb, c_addv(pws4, 3));
    expect_eq(w_add(bw_ws4, 4), nb - 1 * nwb, c_addv(pws4, 1 * nwb + 2));
    expect_eq(w_add(bw_ws4, 8), nb - 2 * nwb, c_addv(pws4, 2 * nwb + 1));
    expect_eq(w_add(bw_ws4, 12), nb - 3 * nwb, c_addv(pws4, 3 * nwb + 0));
}
fn main() -> i32 {
    test_narrow();
    test_wide();
    return 0;
}
