// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040705-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: this file is only #define FIELDS1 + #include "20040629-1.c"
// c-note: FIELDS1 (long long l) is inlined as the first field of
// c-note: bit-fields become plain c_uint fields, every store masked
// c-note: to the C field width (6/11/15, 5/1/26, 16/8/8 bits) and
// c-note: every load masked the same way, per the macro's expected
// c-note: expressions. The self-including T macro (18 ops x 9
// c-note: fields) and the main checks are expanded by hand; the
// c-note: reset assignments before each check are kept exactly as
// c-note: the C macro writes them, including the b.j resets. All
// c-note: b/c/d accesses are inside unsafe (var globals).
extern "C" {
    fn abort() -> void;
}
struct bf_t { l: c_longlong, i: c_uint, j: c_uint, k: c_uint }
var b: bf_t = bf_t { l: 0 as c_longlong, i: 0 as c_uint, j: 0 as c_uint, k: 0 as c_uint };
var c: bf_t = bf_t { l: 0 as c_longlong, i: 0 as c_uint, j: 0 as c_uint, k: 0 as c_uint };
var d: bf_t = bf_t { l: 0 as c_longlong, i: 0 as c_uint, j: 0 as c_uint, k: 0 as c_uint };
fn ret1() -> c_uint {
    unsafe {
        return b.i & (63 as c_uint);
    }
}
fn ret2() -> c_uint {
    unsafe {
        return b.j & (2047 as c_uint);
    }
}
fn ret3() -> c_uint {
    unsafe {
        return b.k & (32767 as c_uint);
    }
}
fn ret4() -> c_uint {
    unsafe {
        return c.i & (31 as c_uint);
    }
}
fn ret5() -> c_uint {
    unsafe {
        return c.j & (1 as c_uint);
    }
}
fn ret6() -> c_uint {
    unsafe {
        return c.k & (67108863 as c_uint);
    }
}
fn ret7() -> c_uint {
    unsafe {
        return d.i & (65535 as c_uint);
    }
}
fn ret8() -> c_uint {
    unsafe {
        return d.j & (255 as c_uint);
    }
}
fn ret9() -> c_uint {
    unsafe {
        return d.k & (255 as c_uint);
    }
}
fn fn1_1(x: c_uint) -> void {
    unsafe {
        b.i = (b.i + x) & (63 as c_uint);
    }
}
fn fn2_1(x: c_uint) -> void {
    unsafe {
        b.j = (b.j + x) & (2047 as c_uint);
    }
}
fn fn3_1(x: c_uint) -> void {
    unsafe {
        b.k = (b.k + x) & (32767 as c_uint);
    }
}
fn fn4_1(x: c_uint) -> void {
    unsafe {
        c.i = (c.i + x) & (31 as c_uint);
    }
}
fn fn5_1(x: c_uint) -> void {
    unsafe {
        c.j = (c.j + x) & (1 as c_uint);
    }
}
fn fn6_1(x: c_uint) -> void {
    unsafe {
        c.k = (c.k + x) & (67108863 as c_uint);
    }
}
fn fn7_1(x: c_uint) -> void {
    unsafe {
        d.i = (d.i + x) & (65535 as c_uint);
    }
}
fn fn8_1(x: c_uint) -> void {
    unsafe {
        d.j = (d.j + x) & (255 as c_uint);
    }
}
fn fn9_1(x: c_uint) -> void {
    unsafe {
        d.k = (d.k + x) & (255 as c_uint);
    }
}
fn fn1_2(x: c_uint) -> void {
    unsafe {
        b.i = (b.i + (1 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_2(x: c_uint) -> void {
    unsafe {
        b.j = (b.j + (1 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_2(x: c_uint) -> void {
    unsafe {
        b.k = (b.k + (1 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_2(x: c_uint) -> void {
    unsafe {
        c.i = (c.i + (1 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_2(x: c_uint) -> void {
    unsafe {
        c.j = (c.j + (1 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_2(x: c_uint) -> void {
    unsafe {
        c.k = (c.k + (1 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_2(x: c_uint) -> void {
    unsafe {
        d.i = (d.i + (1 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_2(x: c_uint) -> void {
    unsafe {
        d.j = (d.j + (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_2(x: c_uint) -> void {
    unsafe {
        d.k = (d.k + (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_3(x: c_uint) -> void {
    unsafe {
        b.i = (b.i + (1 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_3(x: c_uint) -> void {
    unsafe {
        b.j = (b.j + (1 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_3(x: c_uint) -> void {
    unsafe {
        b.k = (b.k + (1 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_3(x: c_uint) -> void {
    unsafe {
        c.i = (c.i + (1 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_3(x: c_uint) -> void {
    unsafe {
        c.j = (c.j + (1 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_3(x: c_uint) -> void {
    unsafe {
        c.k = (c.k + (1 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_3(x: c_uint) -> void {
    unsafe {
        d.i = (d.i + (1 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_3(x: c_uint) -> void {
    unsafe {
        d.j = (d.j + (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_3(x: c_uint) -> void {
    unsafe {
        d.k = (d.k + (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_4(x: c_uint) -> void {
    unsafe {
        b.i = (b.i - x) & (63 as c_uint);
    }
}
fn fn2_4(x: c_uint) -> void {
    unsafe {
        b.j = (b.j - x) & (2047 as c_uint);
    }
}
fn fn3_4(x: c_uint) -> void {
    unsafe {
        b.k = (b.k - x) & (32767 as c_uint);
    }
}
fn fn4_4(x: c_uint) -> void {
    unsafe {
        c.i = (c.i - x) & (31 as c_uint);
    }
}
fn fn5_4(x: c_uint) -> void {
    unsafe {
        c.j = (c.j - x) & (1 as c_uint);
    }
}
fn fn6_4(x: c_uint) -> void {
    unsafe {
        c.k = (c.k - x) & (67108863 as c_uint);
    }
}
fn fn7_4(x: c_uint) -> void {
    unsafe {
        d.i = (d.i - x) & (65535 as c_uint);
    }
}
fn fn8_4(x: c_uint) -> void {
    unsafe {
        d.j = (d.j - x) & (255 as c_uint);
    }
}
fn fn9_4(x: c_uint) -> void {
    unsafe {
        d.k = (d.k - x) & (255 as c_uint);
    }
}
fn fn1_5(x: c_uint) -> void {
    unsafe {
        b.i = (b.i - (1 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_5(x: c_uint) -> void {
    unsafe {
        b.j = (b.j - (1 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_5(x: c_uint) -> void {
    unsafe {
        b.k = (b.k - (1 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_5(x: c_uint) -> void {
    unsafe {
        c.i = (c.i - (1 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_5(x: c_uint) -> void {
    unsafe {
        c.j = (c.j - (1 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_5(x: c_uint) -> void {
    unsafe {
        c.k = (c.k - (1 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_5(x: c_uint) -> void {
    unsafe {
        d.i = (d.i - (1 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_5(x: c_uint) -> void {
    unsafe {
        d.j = (d.j - (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_5(x: c_uint) -> void {
    unsafe {
        d.k = (d.k - (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_6(x: c_uint) -> void {
    unsafe {
        b.i = (b.i - (1 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_6(x: c_uint) -> void {
    unsafe {
        b.j = (b.j - (1 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_6(x: c_uint) -> void {
    unsafe {
        b.k = (b.k - (1 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_6(x: c_uint) -> void {
    unsafe {
        c.i = (c.i - (1 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_6(x: c_uint) -> void {
    unsafe {
        c.j = (c.j - (1 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_6(x: c_uint) -> void {
    unsafe {
        c.k = (c.k - (1 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_6(x: c_uint) -> void {
    unsafe {
        d.i = (d.i - (1 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_6(x: c_uint) -> void {
    unsafe {
        d.j = (d.j - (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_6(x: c_uint) -> void {
    unsafe {
        d.k = (d.k - (1 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_7(x: c_uint) -> void {
    unsafe {
        b.i = (b.i & x) & (63 as c_uint);
    }
}
fn fn2_7(x: c_uint) -> void {
    unsafe {
        b.j = (b.j & x) & (2047 as c_uint);
    }
}
fn fn3_7(x: c_uint) -> void {
    unsafe {
        b.k = (b.k & x) & (32767 as c_uint);
    }
}
fn fn4_7(x: c_uint) -> void {
    unsafe {
        c.i = (c.i & x) & (31 as c_uint);
    }
}
fn fn5_7(x: c_uint) -> void {
    unsafe {
        c.j = (c.j & x) & (1 as c_uint);
    }
}
fn fn6_7(x: c_uint) -> void {
    unsafe {
        c.k = (c.k & x) & (67108863 as c_uint);
    }
}
fn fn7_7(x: c_uint) -> void {
    unsafe {
        d.i = (d.i & x) & (65535 as c_uint);
    }
}
fn fn8_7(x: c_uint) -> void {
    unsafe {
        d.j = (d.j & x) & (255 as c_uint);
    }
}
fn fn9_7(x: c_uint) -> void {
    unsafe {
        d.k = (d.k & x) & (255 as c_uint);
    }
}
fn fn1_8(x: c_uint) -> void {
    unsafe {
        b.i = (b.i | x) & (63 as c_uint);
    }
}
fn fn2_8(x: c_uint) -> void {
    unsafe {
        b.j = (b.j | x) & (2047 as c_uint);
    }
}
fn fn3_8(x: c_uint) -> void {
    unsafe {
        b.k = (b.k | x) & (32767 as c_uint);
    }
}
fn fn4_8(x: c_uint) -> void {
    unsafe {
        c.i = (c.i | x) & (31 as c_uint);
    }
}
fn fn5_8(x: c_uint) -> void {
    unsafe {
        c.j = (c.j | x) & (1 as c_uint);
    }
}
fn fn6_8(x: c_uint) -> void {
    unsafe {
        c.k = (c.k | x) & (67108863 as c_uint);
    }
}
fn fn7_8(x: c_uint) -> void {
    unsafe {
        d.i = (d.i | x) & (65535 as c_uint);
    }
}
fn fn8_8(x: c_uint) -> void {
    unsafe {
        d.j = (d.j | x) & (255 as c_uint);
    }
}
fn fn9_8(x: c_uint) -> void {
    unsafe {
        d.k = (d.k | x) & (255 as c_uint);
    }
}
fn fn1_9(x: c_uint) -> void {
    unsafe {
        b.i = (b.i ^ x) & (63 as c_uint);
    }
}
fn fn2_9(x: c_uint) -> void {
    unsafe {
        b.j = (b.j ^ x) & (2047 as c_uint);
    }
}
fn fn3_9(x: c_uint) -> void {
    unsafe {
        b.k = (b.k ^ x) & (32767 as c_uint);
    }
}
fn fn4_9(x: c_uint) -> void {
    unsafe {
        c.i = (c.i ^ x) & (31 as c_uint);
    }
}
fn fn5_9(x: c_uint) -> void {
    unsafe {
        c.j = (c.j ^ x) & (1 as c_uint);
    }
}
fn fn6_9(x: c_uint) -> void {
    unsafe {
        c.k = (c.k ^ x) & (67108863 as c_uint);
    }
}
fn fn7_9(x: c_uint) -> void {
    unsafe {
        d.i = (d.i ^ x) & (65535 as c_uint);
    }
}
fn fn8_9(x: c_uint) -> void {
    unsafe {
        d.j = (d.j ^ x) & (255 as c_uint);
    }
}
fn fn9_9(x: c_uint) -> void {
    unsafe {
        d.k = (d.k ^ x) & (255 as c_uint);
    }
}
fn fn1_a(x: c_uint) -> void {
    unsafe {
        b.i = (b.i / x) & (63 as c_uint);
    }
}
fn fn2_a(x: c_uint) -> void {
    unsafe {
        b.j = (b.j / x) & (2047 as c_uint);
    }
}
fn fn3_a(x: c_uint) -> void {
    unsafe {
        b.k = (b.k / x) & (32767 as c_uint);
    }
}
fn fn4_a(x: c_uint) -> void {
    unsafe {
        c.i = (c.i / x) & (31 as c_uint);
    }
}
fn fn5_a(x: c_uint) -> void {
    unsafe {
        c.j = (c.j / x) & (1 as c_uint);
    }
}
fn fn6_a(x: c_uint) -> void {
    unsafe {
        c.k = (c.k / x) & (67108863 as c_uint);
    }
}
fn fn7_a(x: c_uint) -> void {
    unsafe {
        d.i = (d.i / x) & (65535 as c_uint);
    }
}
fn fn8_a(x: c_uint) -> void {
    unsafe {
        d.j = (d.j / x) & (255 as c_uint);
    }
}
fn fn9_a(x: c_uint) -> void {
    unsafe {
        d.k = (d.k / x) & (255 as c_uint);
    }
}
fn fn1_b(x: c_uint) -> void {
    unsafe {
        b.i = (b.i % x) & (63 as c_uint);
    }
}
fn fn2_b(x: c_uint) -> void {
    unsafe {
        b.j = (b.j % x) & (2047 as c_uint);
    }
}
fn fn3_b(x: c_uint) -> void {
    unsafe {
        b.k = (b.k % x) & (32767 as c_uint);
    }
}
fn fn4_b(x: c_uint) -> void {
    unsafe {
        c.i = (c.i % x) & (31 as c_uint);
    }
}
fn fn5_b(x: c_uint) -> void {
    unsafe {
        c.j = (c.j % x) & (1 as c_uint);
    }
}
fn fn6_b(x: c_uint) -> void {
    unsafe {
        c.k = (c.k % x) & (67108863 as c_uint);
    }
}
fn fn7_b(x: c_uint) -> void {
    unsafe {
        d.i = (d.i % x) & (65535 as c_uint);
    }
}
fn fn8_b(x: c_uint) -> void {
    unsafe {
        d.j = (d.j % x) & (255 as c_uint);
    }
}
fn fn9_b(x: c_uint) -> void {
    unsafe {
        d.k = (d.k % x) & (255 as c_uint);
    }
}
fn fn1_c(x: c_uint) -> void {
    unsafe {
        b.i = (b.i + (3 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_c(x: c_uint) -> void {
    unsafe {
        b.j = (b.j + (3 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_c(x: c_uint) -> void {
    unsafe {
        b.k = (b.k + (3 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_c(x: c_uint) -> void {
    unsafe {
        c.i = (c.i + (3 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_c(x: c_uint) -> void {
    unsafe {
        c.j = (c.j + (3 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_c(x: c_uint) -> void {
    unsafe {
        c.k = (c.k + (3 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_c(x: c_uint) -> void {
    unsafe {
        d.i = (d.i + (3 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_c(x: c_uint) -> void {
    unsafe {
        d.j = (d.j + (3 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_c(x: c_uint) -> void {
    unsafe {
        d.k = (d.k + (3 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_d(x: c_uint) -> void {
    unsafe {
        b.i = (b.i - (7 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_d(x: c_uint) -> void {
    unsafe {
        b.j = (b.j - (7 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_d(x: c_uint) -> void {
    unsafe {
        b.k = (b.k - (7 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_d(x: c_uint) -> void {
    unsafe {
        c.i = (c.i - (7 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_d(x: c_uint) -> void {
    unsafe {
        c.j = (c.j - (7 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_d(x: c_uint) -> void {
    unsafe {
        c.k = (c.k - (7 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_d(x: c_uint) -> void {
    unsafe {
        d.i = (d.i - (7 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_d(x: c_uint) -> void {
    unsafe {
        d.j = (d.j - (7 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_d(x: c_uint) -> void {
    unsafe {
        d.k = (d.k - (7 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_e(x: c_uint) -> void {
    unsafe {
        b.i = (b.i & (21 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_e(x: c_uint) -> void {
    unsafe {
        b.j = (b.j & (21 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_e(x: c_uint) -> void {
    unsafe {
        b.k = (b.k & (21 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_e(x: c_uint) -> void {
    unsafe {
        c.i = (c.i & (21 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_e(x: c_uint) -> void {
    unsafe {
        c.j = (c.j & (21 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_e(x: c_uint) -> void {
    unsafe {
        c.k = (c.k & (21 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_e(x: c_uint) -> void {
    unsafe {
        d.i = (d.i & (21 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_e(x: c_uint) -> void {
    unsafe {
        d.j = (d.j & (21 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_e(x: c_uint) -> void {
    unsafe {
        d.k = (d.k & (21 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_f(x: c_uint) -> void {
    unsafe {
        b.i = (b.i | (19 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_f(x: c_uint) -> void {
    unsafe {
        b.j = (b.j | (19 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_f(x: c_uint) -> void {
    unsafe {
        b.k = (b.k | (19 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_f(x: c_uint) -> void {
    unsafe {
        c.i = (c.i | (19 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_f(x: c_uint) -> void {
    unsafe {
        c.j = (c.j | (19 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_f(x: c_uint) -> void {
    unsafe {
        c.k = (c.k | (19 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_f(x: c_uint) -> void {
    unsafe {
        d.i = (d.i | (19 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_f(x: c_uint) -> void {
    unsafe {
        d.j = (d.j | (19 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_f(x: c_uint) -> void {
    unsafe {
        d.k = (d.k | (19 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_g(x: c_uint) -> void {
    unsafe {
        b.i = (b.i ^ (37 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_g(x: c_uint) -> void {
    unsafe {
        b.j = (b.j ^ (37 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_g(x: c_uint) -> void {
    unsafe {
        b.k = (b.k ^ (37 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_g(x: c_uint) -> void {
    unsafe {
        c.i = (c.i ^ (37 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_g(x: c_uint) -> void {
    unsafe {
        c.j = (c.j ^ (37 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_g(x: c_uint) -> void {
    unsafe {
        c.k = (c.k ^ (37 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_g(x: c_uint) -> void {
    unsafe {
        d.i = (d.i ^ (37 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_g(x: c_uint) -> void {
    unsafe {
        d.j = (d.j ^ (37 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_g(x: c_uint) -> void {
    unsafe {
        d.k = (d.k ^ (37 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_h(x: c_uint) -> void {
    unsafe {
        b.i = (b.i / (17 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_h(x: c_uint) -> void {
    unsafe {
        b.j = (b.j / (17 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_h(x: c_uint) -> void {
    unsafe {
        b.k = (b.k / (17 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_h(x: c_uint) -> void {
    unsafe {
        c.i = (c.i / (17 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_h(x: c_uint) -> void {
    unsafe {
        c.j = (c.j / (17 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_h(x: c_uint) -> void {
    unsafe {
        c.k = (c.k / (17 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_h(x: c_uint) -> void {
    unsafe {
        d.i = (d.i / (17 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_h(x: c_uint) -> void {
    unsafe {
        d.j = (d.j / (17 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_h(x: c_uint) -> void {
    unsafe {
        d.k = (d.k / (17 as c_uint)) & (255 as c_uint);
    }
}
fn fn1_i(x: c_uint) -> void {
    unsafe {
        b.i = (b.i % (19 as c_uint)) & (63 as c_uint);
    }
}
fn fn2_i(x: c_uint) -> void {
    unsafe {
        b.j = (b.j % (19 as c_uint)) & (2047 as c_uint);
    }
}
fn fn3_i(x: c_uint) -> void {
    unsafe {
        b.k = (b.k % (19 as c_uint)) & (32767 as c_uint);
    }
}
fn fn4_i(x: c_uint) -> void {
    unsafe {
        c.i = (c.i % (19 as c_uint)) & (31 as c_uint);
    }
}
fn fn5_i(x: c_uint) -> void {
    unsafe {
        c.j = (c.j % (19 as c_uint)) & (1 as c_uint);
    }
}
fn fn6_i(x: c_uint) -> void {
    unsafe {
        c.k = (c.k % (19 as c_uint)) & (67108863 as c_uint);
    }
}
fn fn7_i(x: c_uint) -> void {
    unsafe {
        d.i = (d.i % (19 as c_uint)) & (65535 as c_uint);
    }
}
fn fn8_i(x: c_uint) -> void {
    unsafe {
        d.j = (d.j % (19 as c_uint)) & (255 as c_uint);
    }
}
fn fn9_i(x: c_uint) -> void {
    unsafe {
        d.k = (d.k % (19 as c_uint)) & (255 as c_uint);
    }
}
fn chkfail() -> void {
    abort();
}
fn main() -> i32 {
    unsafe {
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_1(3 as c_uint);
        if (ret1() != ((51 as c_uint + 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_1(251 as c_uint);
        if (ret2() != ((636 as c_uint + 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_1(13279 as c_uint);
        if (ret3() != ((31278 as c_uint + 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_1(24 as c_uint);
        if (ret4() != ((21 as c_uint + 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_1(1 as c_uint);
        if (ret5() != ((1 as c_uint + 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_1(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint + 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_1(713 as c_uint);
        if (ret7() != ((26812 as c_uint + 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_1(17 as c_uint);
        if (ret8() != ((156 as c_uint + 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_1(199 as c_uint);
        if (ret9() != ((187 as c_uint + 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_2(3 as c_uint);
        if (ret1() != ((51 as c_uint + (1 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_2(251 as c_uint);
        if (ret2() != ((636 as c_uint + (1 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_2(13279 as c_uint);
        if (ret3() != ((31278 as c_uint + (1 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_2(24 as c_uint);
        if (ret4() != ((21 as c_uint + (1 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_2(1 as c_uint);
        if (ret5() != ((1 as c_uint + (1 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_2(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint + (1 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_2(713 as c_uint);
        if (ret7() != ((26812 as c_uint + (1 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_2(17 as c_uint);
        if (ret8() != ((156 as c_uint + (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_2(199 as c_uint);
        if (ret9() != ((187 as c_uint + (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_3(3 as c_uint);
        if (ret1() != ((51 as c_uint + (1 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_3(251 as c_uint);
        if (ret2() != ((636 as c_uint + (1 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_3(13279 as c_uint);
        if (ret3() != ((31278 as c_uint + (1 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_3(24 as c_uint);
        if (ret4() != ((21 as c_uint + (1 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_3(1 as c_uint);
        if (ret5() != ((1 as c_uint + (1 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_3(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint + (1 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_3(713 as c_uint);
        if (ret7() != ((26812 as c_uint + (1 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_3(17 as c_uint);
        if (ret8() != ((156 as c_uint + (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_3(199 as c_uint);
        if (ret9() != ((187 as c_uint + (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_4(3 as c_uint);
        if (ret1() != ((51 as c_uint - 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_4(251 as c_uint);
        if (ret2() != ((636 as c_uint - 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_4(13279 as c_uint);
        if (ret3() != ((31278 as c_uint - 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_4(24 as c_uint);
        if (ret4() != ((21 as c_uint - 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_4(1 as c_uint);
        if (ret5() != ((1 as c_uint - 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_4(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint - 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_4(713 as c_uint);
        if (ret7() != ((26812 as c_uint - 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_4(17 as c_uint);
        if (ret8() != ((156 as c_uint - 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_4(199 as c_uint);
        if (ret9() != ((187 as c_uint - 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_5(3 as c_uint);
        if (ret1() != ((51 as c_uint - (1 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_5(251 as c_uint);
        if (ret2() != ((636 as c_uint - (1 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_5(13279 as c_uint);
        if (ret3() != ((31278 as c_uint - (1 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_5(24 as c_uint);
        if (ret4() != ((21 as c_uint - (1 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_5(1 as c_uint);
        if (ret5() != ((1 as c_uint - (1 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_5(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint - (1 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_5(713 as c_uint);
        if (ret7() != ((26812 as c_uint - (1 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_5(17 as c_uint);
        if (ret8() != ((156 as c_uint - (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_5(199 as c_uint);
        if (ret9() != ((187 as c_uint - (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_6(3 as c_uint);
        if (ret1() != ((51 as c_uint - (1 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_6(251 as c_uint);
        if (ret2() != ((636 as c_uint - (1 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_6(13279 as c_uint);
        if (ret3() != ((31278 as c_uint - (1 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_6(24 as c_uint);
        if (ret4() != ((21 as c_uint - (1 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_6(1 as c_uint);
        if (ret5() != ((1 as c_uint - (1 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_6(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint - (1 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_6(713 as c_uint);
        if (ret7() != ((26812 as c_uint - (1 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_6(17 as c_uint);
        if (ret8() != ((156 as c_uint - (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_6(199 as c_uint);
        if (ret9() != ((187 as c_uint - (1 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_7(3 as c_uint);
        if (ret1() != ((51 as c_uint & 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_7(251 as c_uint);
        if (ret2() != ((636 as c_uint & 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_7(13279 as c_uint);
        if (ret3() != ((31278 as c_uint & 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_7(24 as c_uint);
        if (ret4() != ((21 as c_uint & 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_7(1 as c_uint);
        if (ret5() != ((1 as c_uint & 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_7(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint & 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_7(713 as c_uint);
        if (ret7() != ((26812 as c_uint & 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_7(17 as c_uint);
        if (ret8() != ((156 as c_uint & 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_7(199 as c_uint);
        if (ret9() != ((187 as c_uint & 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_8(3 as c_uint);
        if (ret1() != ((51 as c_uint | 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_8(251 as c_uint);
        if (ret2() != ((636 as c_uint | 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_8(13279 as c_uint);
        if (ret3() != ((31278 as c_uint | 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_8(24 as c_uint);
        if (ret4() != ((21 as c_uint | 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_8(1 as c_uint);
        if (ret5() != ((1 as c_uint | 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_8(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint | 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_8(713 as c_uint);
        if (ret7() != ((26812 as c_uint | 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_8(17 as c_uint);
        if (ret8() != ((156 as c_uint | 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_8(199 as c_uint);
        if (ret9() != ((187 as c_uint | 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_9(3 as c_uint);
        if (ret1() != ((51 as c_uint ^ 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_9(251 as c_uint);
        if (ret2() != ((636 as c_uint ^ 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_9(13279 as c_uint);
        if (ret3() != ((31278 as c_uint ^ 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_9(24 as c_uint);
        if (ret4() != ((21 as c_uint ^ 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_9(1 as c_uint);
        if (ret5() != ((1 as c_uint ^ 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_9(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint ^ 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_9(713 as c_uint);
        if (ret7() != ((26812 as c_uint ^ 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_9(17 as c_uint);
        if (ret8() != ((156 as c_uint ^ 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_9(199 as c_uint);
        if (ret9() != ((187 as c_uint ^ 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_a(3 as c_uint);
        if (ret1() != ((51 as c_uint / 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_a(251 as c_uint);
        if (ret2() != ((636 as c_uint / 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_a(13279 as c_uint);
        if (ret3() != ((31278 as c_uint / 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_a(24 as c_uint);
        if (ret4() != ((21 as c_uint / 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_a(1 as c_uint);
        if (ret5() != ((1 as c_uint / 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_a(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint / 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_a(713 as c_uint);
        if (ret7() != ((26812 as c_uint / 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_a(17 as c_uint);
        if (ret8() != ((156 as c_uint / 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_a(199 as c_uint);
        if (ret9() != ((187 as c_uint / 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_b(3 as c_uint);
        if (ret1() != ((51 as c_uint % 3 as c_uint)) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_b(251 as c_uint);
        if (ret2() != ((636 as c_uint % 251 as c_uint)) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_b(13279 as c_uint);
        if (ret3() != ((31278 as c_uint % 13279 as c_uint)) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_b(24 as c_uint);
        if (ret4() != ((21 as c_uint % 24 as c_uint)) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_b(1 as c_uint);
        if (ret5() != ((1 as c_uint % 1 as c_uint)) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_b(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint % 264151 as c_uint)) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_b(713 as c_uint);
        if (ret7() != ((26812 as c_uint % 713 as c_uint)) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_b(17 as c_uint);
        if (ret8() != ((156 as c_uint % 17 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_b(199 as c_uint);
        if (ret9() != ((187 as c_uint % 199 as c_uint)) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_c(3 as c_uint);
        if (ret1() != ((51 as c_uint + (3 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_c(251 as c_uint);
        if (ret2() != ((636 as c_uint + (3 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_c(13279 as c_uint);
        if (ret3() != ((31278 as c_uint + (3 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_c(24 as c_uint);
        if (ret4() != ((21 as c_uint + (3 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_c(1 as c_uint);
        if (ret5() != ((1 as c_uint + (3 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_c(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint + (3 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_c(713 as c_uint);
        if (ret7() != ((26812 as c_uint + (3 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_c(17 as c_uint);
        if (ret8() != ((156 as c_uint + (3 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_c(199 as c_uint);
        if (ret9() != ((187 as c_uint + (3 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_d(3 as c_uint);
        if (ret1() != ((51 as c_uint - (7 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_d(251 as c_uint);
        if (ret2() != ((636 as c_uint - (7 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_d(13279 as c_uint);
        if (ret3() != ((31278 as c_uint - (7 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_d(24 as c_uint);
        if (ret4() != ((21 as c_uint - (7 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_d(1 as c_uint);
        if (ret5() != ((1 as c_uint - (7 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_d(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint - (7 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_d(713 as c_uint);
        if (ret7() != ((26812 as c_uint - (7 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_d(17 as c_uint);
        if (ret8() != ((156 as c_uint - (7 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_d(199 as c_uint);
        if (ret9() != ((187 as c_uint - (7 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_e(3 as c_uint);
        if (ret1() != ((51 as c_uint & (21 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_e(251 as c_uint);
        if (ret2() != ((636 as c_uint & (21 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_e(13279 as c_uint);
        if (ret3() != ((31278 as c_uint & (21 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_e(24 as c_uint);
        if (ret4() != ((21 as c_uint & (21 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_e(1 as c_uint);
        if (ret5() != ((1 as c_uint & (21 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_e(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint & (21 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_e(713 as c_uint);
        if (ret7() != ((26812 as c_uint & (21 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_e(17 as c_uint);
        if (ret8() != ((156 as c_uint & (21 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_e(199 as c_uint);
        if (ret9() != ((187 as c_uint & (21 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_f(3 as c_uint);
        if (ret1() != ((51 as c_uint | (19 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_f(251 as c_uint);
        if (ret2() != ((636 as c_uint | (19 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_f(13279 as c_uint);
        if (ret3() != ((31278 as c_uint | (19 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_f(24 as c_uint);
        if (ret4() != ((21 as c_uint | (19 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_f(1 as c_uint);
        if (ret5() != ((1 as c_uint | (19 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_f(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint | (19 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_f(713 as c_uint);
        if (ret7() != ((26812 as c_uint | (19 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_f(17 as c_uint);
        if (ret8() != ((156 as c_uint | (19 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_f(199 as c_uint);
        if (ret9() != ((187 as c_uint | (19 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_g(3 as c_uint);
        if (ret1() != ((51 as c_uint ^ (37 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_g(251 as c_uint);
        if (ret2() != ((636 as c_uint ^ (37 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_g(13279 as c_uint);
        if (ret3() != ((31278 as c_uint ^ (37 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_g(24 as c_uint);
        if (ret4() != ((21 as c_uint ^ (37 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_g(1 as c_uint);
        if (ret5() != ((1 as c_uint ^ (37 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_g(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint ^ (37 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_g(713 as c_uint);
        if (ret7() != ((26812 as c_uint ^ (37 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_g(17 as c_uint);
        if (ret8() != ((156 as c_uint ^ (37 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_g(199 as c_uint);
        if (ret9() != ((187 as c_uint ^ (37 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_h(3 as c_uint);
        if (ret1() != ((51 as c_uint / (17 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_h(251 as c_uint);
        if (ret2() != ((636 as c_uint / (17 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_h(13279 as c_uint);
        if (ret3() != ((31278 as c_uint / (17 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_h(24 as c_uint);
        if (ret4() != ((21 as c_uint / (17 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_h(1 as c_uint);
        if (ret5() != ((1 as c_uint / (17 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_h(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint / (17 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_h(713 as c_uint);
        if (ret7() != ((26812 as c_uint / (17 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_h(17 as c_uint);
        if (ret8() != ((156 as c_uint / (17 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_h(199 as c_uint);
        if (ret9() != ((187 as c_uint / (17 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        b.j = (636 as c_uint) & (2047 as c_uint);
        b.k = (31278 as c_uint) & (32767 as c_uint);
        c.i = (21 as c_uint) & (31 as c_uint);
        c.j = (1 as c_uint) & (1 as c_uint);
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        d.i = (26812 as c_uint) & (65535 as c_uint);
        d.j = (156 as c_uint) & (255 as c_uint);
        d.k = (187 as c_uint) & (255 as c_uint);
        b.i = (51 as c_uint) & (63 as c_uint);
        fn1_i(3 as c_uint);
        if (ret1() != ((51 as c_uint % (19 as c_uint))) & (63 as c_uint)) {
            abort();
        }
        b.i = (51 as c_uint) & (63 as c_uint);
        fn2_i(251 as c_uint);
        if (ret2() != ((636 as c_uint % (19 as c_uint))) & (2047 as c_uint)) {
            abort();
        }
        b.j = (636 as c_uint) & (2047 as c_uint);
        fn3_i(13279 as c_uint);
        if (ret3() != ((31278 as c_uint % (19 as c_uint))) & (32767 as c_uint)) {
            abort();
        }
        b.j = (31278 as c_uint) & (2047 as c_uint);
        fn4_i(24 as c_uint);
        if (ret4() != ((21 as c_uint % (19 as c_uint))) & (31 as c_uint)) {
            abort();
        }
        c.i = (21 as c_uint) & (31 as c_uint);
        fn5_i(1 as c_uint);
        if (ret5() != ((1 as c_uint % (19 as c_uint))) & (1 as c_uint)) {
            abort();
        }
        c.j = (1 as c_uint) & (1 as c_uint);
        fn6_i(264151 as c_uint);
        if (ret6() != ((33554432 as c_uint % (19 as c_uint))) & (67108863 as c_uint)) {
            abort();
        }
        c.k = (33554432 as c_uint) & (67108863 as c_uint);
        fn7_i(713 as c_uint);
        if (ret7() != ((26812 as c_uint % (19 as c_uint))) & (65535 as c_uint)) {
            abort();
        }
        d.i = (26812 as c_uint) & (65535 as c_uint);
        fn8_i(17 as c_uint);
        if (ret8() != ((156 as c_uint % (19 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.j = (156 as c_uint) & (255 as c_uint);
        fn9_i(199 as c_uint);
        if (ret9() != ((187 as c_uint % (19 as c_uint))) & (255 as c_uint)) {
            abort();
        }
        d.k = (187 as c_uint) & (255 as c_uint);
    }
    return 0;
}
