// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020108-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #if CHAR_BIT == 8 resolved to the 8-bit case; __attribute__((mode(QI/HI/SI)))
// c-note: types become fixed-width u8/i8, u16/i16, u32/i32; the REPEAT_* and CAT
// c-note: macros are expanded by hand into individual fns and checks; the
// c-note: unsigned 0xffffffff literal is built from 16-bit chunks as U32MAX.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const U32MAX: u32 = ((0xffff as u32) << (16 as u32)) | (0xffff as u32);
fn ashift_qi_0(n: u8) -> u8 { return n << (0 as u8); }
fn ashift_qi_1(n: u8) -> u8 { return n << (1 as u8); }
fn ashift_qi_2(n: u8) -> u8 { return n << (2 as u8); }
fn ashift_qi_3(n: u8) -> u8 { return n << (3 as u8); }
fn ashift_qi_4(n: u8) -> u8 { return n << (4 as u8); }
fn ashift_qi_5(n: u8) -> u8 { return n << (5 as u8); }
fn ashift_qi_6(n: u8) -> u8 { return n << (6 as u8); }
fn ashift_qi_7(n: u8) -> u8 { return n << (7 as u8); }
fn lshiftrt_qi_0(n: u8) -> u8 { return n >> (0 as u8); }
fn lshiftrt_qi_1(n: u8) -> u8 { return n >> (1 as u8); }
fn lshiftrt_qi_2(n: u8) -> u8 { return n >> (2 as u8); }
fn lshiftrt_qi_3(n: u8) -> u8 { return n >> (3 as u8); }
fn lshiftrt_qi_4(n: u8) -> u8 { return n >> (4 as u8); }
fn lshiftrt_qi_5(n: u8) -> u8 { return n >> (5 as u8); }
fn lshiftrt_qi_6(n: u8) -> u8 { return n >> (6 as u8); }
fn lshiftrt_qi_7(n: u8) -> u8 { return n >> (7 as u8); }
fn ashiftrt_qi_0(n: i8) -> i8 { return n >> (0 as i8); }
fn ashiftrt_qi_1(n: i8) -> i8 { return n >> (1 as i8); }
fn ashiftrt_qi_2(n: i8) -> i8 { return n >> (2 as i8); }
fn ashiftrt_qi_3(n: i8) -> i8 { return n >> (3 as i8); }
fn ashiftrt_qi_4(n: i8) -> i8 { return n >> (4 as i8); }
fn ashiftrt_qi_5(n: i8) -> i8 { return n >> (5 as i8); }
fn ashiftrt_qi_6(n: i8) -> i8 { return n >> (6 as i8); }
fn ashiftrt_qi_7(n: i8) -> i8 { return n >> (7 as i8); }
fn ashift_hi_0(n: u16) -> u16 { return n << (0 as u16); }
fn ashift_hi_1(n: u16) -> u16 { return n << (1 as u16); }
fn ashift_hi_2(n: u16) -> u16 { return n << (2 as u16); }
fn ashift_hi_3(n: u16) -> u16 { return n << (3 as u16); }
fn ashift_hi_4(n: u16) -> u16 { return n << (4 as u16); }
fn ashift_hi_5(n: u16) -> u16 { return n << (5 as u16); }
fn ashift_hi_6(n: u16) -> u16 { return n << (6 as u16); }
fn ashift_hi_7(n: u16) -> u16 { return n << (7 as u16); }
fn ashift_hi_8(n: u16) -> u16 { return n << (8 as u16); }
fn ashift_hi_9(n: u16) -> u16 { return n << (9 as u16); }
fn ashift_hi_10(n: u16) -> u16 { return n << (10 as u16); }
fn ashift_hi_11(n: u16) -> u16 { return n << (11 as u16); }
fn ashift_hi_12(n: u16) -> u16 { return n << (12 as u16); }
fn ashift_hi_13(n: u16) -> u16 { return n << (13 as u16); }
fn ashift_hi_14(n: u16) -> u16 { return n << (14 as u16); }
fn ashift_hi_15(n: u16) -> u16 { return n << (15 as u16); }
fn lshiftrt_hi_0(n: u16) -> u16 { return n >> (0 as u16); }
fn lshiftrt_hi_1(n: u16) -> u16 { return n >> (1 as u16); }
fn lshiftrt_hi_2(n: u16) -> u16 { return n >> (2 as u16); }
fn lshiftrt_hi_3(n: u16) -> u16 { return n >> (3 as u16); }
fn lshiftrt_hi_4(n: u16) -> u16 { return n >> (4 as u16); }
fn lshiftrt_hi_5(n: u16) -> u16 { return n >> (5 as u16); }
fn lshiftrt_hi_6(n: u16) -> u16 { return n >> (6 as u16); }
fn lshiftrt_hi_7(n: u16) -> u16 { return n >> (7 as u16); }
fn lshiftrt_hi_8(n: u16) -> u16 { return n >> (8 as u16); }
fn lshiftrt_hi_9(n: u16) -> u16 { return n >> (9 as u16); }
fn lshiftrt_hi_10(n: u16) -> u16 { return n >> (10 as u16); }
fn lshiftrt_hi_11(n: u16) -> u16 { return n >> (11 as u16); }
fn lshiftrt_hi_12(n: u16) -> u16 { return n >> (12 as u16); }
fn lshiftrt_hi_13(n: u16) -> u16 { return n >> (13 as u16); }
fn lshiftrt_hi_14(n: u16) -> u16 { return n >> (14 as u16); }
fn lshiftrt_hi_15(n: u16) -> u16 { return n >> (15 as u16); }
fn ashiftrt_hi_0(n: i16) -> i16 { return n >> (0 as i16); }
fn ashiftrt_hi_1(n: i16) -> i16 { return n >> (1 as i16); }
fn ashiftrt_hi_2(n: i16) -> i16 { return n >> (2 as i16); }
fn ashiftrt_hi_3(n: i16) -> i16 { return n >> (3 as i16); }
fn ashiftrt_hi_4(n: i16) -> i16 { return n >> (4 as i16); }
fn ashiftrt_hi_5(n: i16) -> i16 { return n >> (5 as i16); }
fn ashiftrt_hi_6(n: i16) -> i16 { return n >> (6 as i16); }
fn ashiftrt_hi_7(n: i16) -> i16 { return n >> (7 as i16); }
fn ashiftrt_hi_8(n: i16) -> i16 { return n >> (8 as i16); }
fn ashiftrt_hi_9(n: i16) -> i16 { return n >> (9 as i16); }
fn ashiftrt_hi_10(n: i16) -> i16 { return n >> (10 as i16); }
fn ashiftrt_hi_11(n: i16) -> i16 { return n >> (11 as i16); }
fn ashiftrt_hi_12(n: i16) -> i16 { return n >> (12 as i16); }
fn ashiftrt_hi_13(n: i16) -> i16 { return n >> (13 as i16); }
fn ashiftrt_hi_14(n: i16) -> i16 { return n >> (14 as i16); }
fn ashiftrt_hi_15(n: i16) -> i16 { return n >> (15 as i16); }
fn ashift_si_0(n: u32) -> u32 { return n << (0 as u32); }
fn ashift_si_1(n: u32) -> u32 { return n << (1 as u32); }
fn ashift_si_2(n: u32) -> u32 { return n << (2 as u32); }
fn ashift_si_3(n: u32) -> u32 { return n << (3 as u32); }
fn ashift_si_4(n: u32) -> u32 { return n << (4 as u32); }
fn ashift_si_5(n: u32) -> u32 { return n << (5 as u32); }
fn ashift_si_6(n: u32) -> u32 { return n << (6 as u32); }
fn ashift_si_7(n: u32) -> u32 { return n << (7 as u32); }
fn ashift_si_8(n: u32) -> u32 { return n << (8 as u32); }
fn ashift_si_9(n: u32) -> u32 { return n << (9 as u32); }
fn ashift_si_10(n: u32) -> u32 { return n << (10 as u32); }
fn ashift_si_11(n: u32) -> u32 { return n << (11 as u32); }
fn ashift_si_12(n: u32) -> u32 { return n << (12 as u32); }
fn ashift_si_13(n: u32) -> u32 { return n << (13 as u32); }
fn ashift_si_14(n: u32) -> u32 { return n << (14 as u32); }
fn ashift_si_15(n: u32) -> u32 { return n << (15 as u32); }
fn ashift_si_16(n: u32) -> u32 { return n << (16 as u32); }
fn ashift_si_17(n: u32) -> u32 { return n << (17 as u32); }
fn ashift_si_18(n: u32) -> u32 { return n << (18 as u32); }
fn ashift_si_19(n: u32) -> u32 { return n << (19 as u32); }
fn ashift_si_20(n: u32) -> u32 { return n << (20 as u32); }
fn ashift_si_21(n: u32) -> u32 { return n << (21 as u32); }
fn ashift_si_22(n: u32) -> u32 { return n << (22 as u32); }
fn ashift_si_23(n: u32) -> u32 { return n << (23 as u32); }
fn ashift_si_24(n: u32) -> u32 { return n << (24 as u32); }
fn ashift_si_25(n: u32) -> u32 { return n << (25 as u32); }
fn ashift_si_26(n: u32) -> u32 { return n << (26 as u32); }
fn ashift_si_27(n: u32) -> u32 { return n << (27 as u32); }
fn ashift_si_28(n: u32) -> u32 { return n << (28 as u32); }
fn ashift_si_29(n: u32) -> u32 { return n << (29 as u32); }
fn ashift_si_30(n: u32) -> u32 { return n << (30 as u32); }
fn ashift_si_31(n: u32) -> u32 { return n << (31 as u32); }
fn lshiftrt_si_0(n: u32) -> u32 { return n >> (0 as u32); }
fn lshiftrt_si_1(n: u32) -> u32 { return n >> (1 as u32); }
fn lshiftrt_si_2(n: u32) -> u32 { return n >> (2 as u32); }
fn lshiftrt_si_3(n: u32) -> u32 { return n >> (3 as u32); }
fn lshiftrt_si_4(n: u32) -> u32 { return n >> (4 as u32); }
fn lshiftrt_si_5(n: u32) -> u32 { return n >> (5 as u32); }
fn lshiftrt_si_6(n: u32) -> u32 { return n >> (6 as u32); }
fn lshiftrt_si_7(n: u32) -> u32 { return n >> (7 as u32); }
fn lshiftrt_si_8(n: u32) -> u32 { return n >> (8 as u32); }
fn lshiftrt_si_9(n: u32) -> u32 { return n >> (9 as u32); }
fn lshiftrt_si_10(n: u32) -> u32 { return n >> (10 as u32); }
fn lshiftrt_si_11(n: u32) -> u32 { return n >> (11 as u32); }
fn lshiftrt_si_12(n: u32) -> u32 { return n >> (12 as u32); }
fn lshiftrt_si_13(n: u32) -> u32 { return n >> (13 as u32); }
fn lshiftrt_si_14(n: u32) -> u32 { return n >> (14 as u32); }
fn lshiftrt_si_15(n: u32) -> u32 { return n >> (15 as u32); }
fn lshiftrt_si_16(n: u32) -> u32 { return n >> (16 as u32); }
fn lshiftrt_si_17(n: u32) -> u32 { return n >> (17 as u32); }
fn lshiftrt_si_18(n: u32) -> u32 { return n >> (18 as u32); }
fn lshiftrt_si_19(n: u32) -> u32 { return n >> (19 as u32); }
fn lshiftrt_si_20(n: u32) -> u32 { return n >> (20 as u32); }
fn lshiftrt_si_21(n: u32) -> u32 { return n >> (21 as u32); }
fn lshiftrt_si_22(n: u32) -> u32 { return n >> (22 as u32); }
fn lshiftrt_si_23(n: u32) -> u32 { return n >> (23 as u32); }
fn lshiftrt_si_24(n: u32) -> u32 { return n >> (24 as u32); }
fn lshiftrt_si_25(n: u32) -> u32 { return n >> (25 as u32); }
fn lshiftrt_si_26(n: u32) -> u32 { return n >> (26 as u32); }
fn lshiftrt_si_27(n: u32) -> u32 { return n >> (27 as u32); }
fn lshiftrt_si_28(n: u32) -> u32 { return n >> (28 as u32); }
fn lshiftrt_si_29(n: u32) -> u32 { return n >> (29 as u32); }
fn lshiftrt_si_30(n: u32) -> u32 { return n >> (30 as u32); }
fn lshiftrt_si_31(n: u32) -> u32 { return n >> (31 as u32); }
fn ashiftrt_si_0(n: i32) -> i32 { return n >> (0 as i32); }
fn ashiftrt_si_1(n: i32) -> i32 { return n >> (1 as i32); }
fn ashiftrt_si_2(n: i32) -> i32 { return n >> (2 as i32); }
fn ashiftrt_si_3(n: i32) -> i32 { return n >> (3 as i32); }
fn ashiftrt_si_4(n: i32) -> i32 { return n >> (4 as i32); }
fn ashiftrt_si_5(n: i32) -> i32 { return n >> (5 as i32); }
fn ashiftrt_si_6(n: i32) -> i32 { return n >> (6 as i32); }
fn ashiftrt_si_7(n: i32) -> i32 { return n >> (7 as i32); }
fn ashiftrt_si_8(n: i32) -> i32 { return n >> (8 as i32); }
fn ashiftrt_si_9(n: i32) -> i32 { return n >> (9 as i32); }
fn ashiftrt_si_10(n: i32) -> i32 { return n >> (10 as i32); }
fn ashiftrt_si_11(n: i32) -> i32 { return n >> (11 as i32); }
fn ashiftrt_si_12(n: i32) -> i32 { return n >> (12 as i32); }
fn ashiftrt_si_13(n: i32) -> i32 { return n >> (13 as i32); }
fn ashiftrt_si_14(n: i32) -> i32 { return n >> (14 as i32); }
fn ashiftrt_si_15(n: i32) -> i32 { return n >> (15 as i32); }
fn ashiftrt_si_16(n: i32) -> i32 { return n >> (16 as i32); }
fn ashiftrt_si_17(n: i32) -> i32 { return n >> (17 as i32); }
fn ashiftrt_si_18(n: i32) -> i32 { return n >> (18 as i32); }
fn ashiftrt_si_19(n: i32) -> i32 { return n >> (19 as i32); }
fn ashiftrt_si_20(n: i32) -> i32 { return n >> (20 as i32); }
fn ashiftrt_si_21(n: i32) -> i32 { return n >> (21 as i32); }
fn ashiftrt_si_22(n: i32) -> i32 { return n >> (22 as i32); }
fn ashiftrt_si_23(n: i32) -> i32 { return n >> (23 as i32); }
fn ashiftrt_si_24(n: i32) -> i32 { return n >> (24 as i32); }
fn ashiftrt_si_25(n: i32) -> i32 { return n >> (25 as i32); }
fn ashiftrt_si_26(n: i32) -> i32 { return n >> (26 as i32); }
fn ashiftrt_si_27(n: i32) -> i32 { return n >> (27 as i32); }
fn ashiftrt_si_28(n: i32) -> i32 { return n >> (28 as i32); }
fn ashiftrt_si_29(n: i32) -> i32 { return n >> (29 as i32); }
fn ashiftrt_si_30(n: i32) -> i32 { return n >> (30 as i32); }
fn ashiftrt_si_31(n: i32) -> i32 { return n >> (31 as i32); }
fn main() -> i32 {
    if ashift_qi_0(0xff as u8) != ((0xff as u8) << (0 as u8)) { abort(); }
    if lshiftrt_qi_0(0xff as u8) != ((0xff as u8) >> (0 as u8)) { abort(); }
    if ashiftrt_qi_0((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_0(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_1(0xff as u8) != ((0xff as u8) << (1 as u8)) { abort(); }
    if lshiftrt_qi_1(0xff as u8) != ((0xff as u8) >> (1 as u8)) { abort(); }
    if ashiftrt_qi_1((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_1(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_2(0xff as u8) != ((0xff as u8) << (2 as u8)) { abort(); }
    if lshiftrt_qi_2(0xff as u8) != ((0xff as u8) >> (2 as u8)) { abort(); }
    if ashiftrt_qi_2((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_2(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_3(0xff as u8) != ((0xff as u8) << (3 as u8)) { abort(); }
    if lshiftrt_qi_3(0xff as u8) != ((0xff as u8) >> (3 as u8)) { abort(); }
    if ashiftrt_qi_3((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_3(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_4(0xff as u8) != ((0xff as u8) << (4 as u8)) { abort(); }
    if lshiftrt_qi_4(0xff as u8) != ((0xff as u8) >> (4 as u8)) { abort(); }
    if ashiftrt_qi_4((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_4(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_5(0xff as u8) != ((0xff as u8) << (5 as u8)) { abort(); }
    if lshiftrt_qi_5(0xff as u8) != ((0xff as u8) >> (5 as u8)) { abort(); }
    if ashiftrt_qi_5((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_5(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_6(0xff as u8) != ((0xff as u8) << (6 as u8)) { abort(); }
    if lshiftrt_qi_6(0xff as u8) != ((0xff as u8) >> (6 as u8)) { abort(); }
    if ashiftrt_qi_6((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_6(0 as i8) != (0 as i8) { abort(); }
    if ashift_qi_7(0xff as u8) != ((0xff as u8) << (7 as u8)) { abort(); }
    if lshiftrt_qi_7(0xff as u8) != ((0xff as u8) >> (7 as u8)) { abort(); }
    if ashiftrt_qi_7((-1) as i8) != ((-1) as i8) { abort(); }
    if ashiftrt_qi_7(0 as i8) != (0 as i8) { abort(); }
    if ashift_hi_0(0xffff as u16) != ((0xffff as u16) << (0 as u16)) { abort(); }
    if lshiftrt_hi_0(0xffff as u16) != ((0xffff as u16) >> (0 as u16)) { abort(); }
    if ashiftrt_hi_0((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_0(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_1(0xffff as u16) != ((0xffff as u16) << (1 as u16)) { abort(); }
    if lshiftrt_hi_1(0xffff as u16) != ((0xffff as u16) >> (1 as u16)) { abort(); }
    if ashiftrt_hi_1((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_1(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_2(0xffff as u16) != ((0xffff as u16) << (2 as u16)) { abort(); }
    if lshiftrt_hi_2(0xffff as u16) != ((0xffff as u16) >> (2 as u16)) { abort(); }
    if ashiftrt_hi_2((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_2(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_3(0xffff as u16) != ((0xffff as u16) << (3 as u16)) { abort(); }
    if lshiftrt_hi_3(0xffff as u16) != ((0xffff as u16) >> (3 as u16)) { abort(); }
    if ashiftrt_hi_3((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_3(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_4(0xffff as u16) != ((0xffff as u16) << (4 as u16)) { abort(); }
    if lshiftrt_hi_4(0xffff as u16) != ((0xffff as u16) >> (4 as u16)) { abort(); }
    if ashiftrt_hi_4((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_4(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_5(0xffff as u16) != ((0xffff as u16) << (5 as u16)) { abort(); }
    if lshiftrt_hi_5(0xffff as u16) != ((0xffff as u16) >> (5 as u16)) { abort(); }
    if ashiftrt_hi_5((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_5(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_6(0xffff as u16) != ((0xffff as u16) << (6 as u16)) { abort(); }
    if lshiftrt_hi_6(0xffff as u16) != ((0xffff as u16) >> (6 as u16)) { abort(); }
    if ashiftrt_hi_6((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_6(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_7(0xffff as u16) != ((0xffff as u16) << (7 as u16)) { abort(); }
    if lshiftrt_hi_7(0xffff as u16) != ((0xffff as u16) >> (7 as u16)) { abort(); }
    if ashiftrt_hi_7((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_7(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_8(0xffff as u16) != ((0xffff as u16) << (8 as u16)) { abort(); }
    if lshiftrt_hi_8(0xffff as u16) != ((0xffff as u16) >> (8 as u16)) { abort(); }
    if ashiftrt_hi_8((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_8(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_9(0xffff as u16) != ((0xffff as u16) << (9 as u16)) { abort(); }
    if lshiftrt_hi_9(0xffff as u16) != ((0xffff as u16) >> (9 as u16)) { abort(); }
    if ashiftrt_hi_9((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_9(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_10(0xffff as u16) != ((0xffff as u16) << (10 as u16)) { abort(); }
    if lshiftrt_hi_10(0xffff as u16) != ((0xffff as u16) >> (10 as u16)) { abort(); }
    if ashiftrt_hi_10((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_10(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_11(0xffff as u16) != ((0xffff as u16) << (11 as u16)) { abort(); }
    if lshiftrt_hi_11(0xffff as u16) != ((0xffff as u16) >> (11 as u16)) { abort(); }
    if ashiftrt_hi_11((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_11(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_12(0xffff as u16) != ((0xffff as u16) << (12 as u16)) { abort(); }
    if lshiftrt_hi_12(0xffff as u16) != ((0xffff as u16) >> (12 as u16)) { abort(); }
    if ashiftrt_hi_12((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_12(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_13(0xffff as u16) != ((0xffff as u16) << (13 as u16)) { abort(); }
    if lshiftrt_hi_13(0xffff as u16) != ((0xffff as u16) >> (13 as u16)) { abort(); }
    if ashiftrt_hi_13((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_13(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_14(0xffff as u16) != ((0xffff as u16) << (14 as u16)) { abort(); }
    if lshiftrt_hi_14(0xffff as u16) != ((0xffff as u16) >> (14 as u16)) { abort(); }
    if ashiftrt_hi_14((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_14(0 as i16) != (0 as i16) { abort(); }
    if ashift_hi_15(0xffff as u16) != ((0xffff as u16) << (15 as u16)) { abort(); }
    if lshiftrt_hi_15(0xffff as u16) != ((0xffff as u16) >> (15 as u16)) { abort(); }
    if ashiftrt_hi_15((-1) as i16) != ((-1) as i16) { abort(); }
    if ashiftrt_hi_15(0 as i16) != (0 as i16) { abort(); }
    if ashift_si_0(U32MAX) != (U32MAX << (0 as u32)) { abort(); }
    if lshiftrt_si_0(U32MAX) != (U32MAX >> (0 as u32)) { abort(); }
    if ashiftrt_si_0((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_0(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_1(U32MAX) != (U32MAX << (1 as u32)) { abort(); }
    if lshiftrt_si_1(U32MAX) != (U32MAX >> (1 as u32)) { abort(); }
    if ashiftrt_si_1((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_1(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_2(U32MAX) != (U32MAX << (2 as u32)) { abort(); }
    if lshiftrt_si_2(U32MAX) != (U32MAX >> (2 as u32)) { abort(); }
    if ashiftrt_si_2((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_2(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_3(U32MAX) != (U32MAX << (3 as u32)) { abort(); }
    if lshiftrt_si_3(U32MAX) != (U32MAX >> (3 as u32)) { abort(); }
    if ashiftrt_si_3((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_3(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_4(U32MAX) != (U32MAX << (4 as u32)) { abort(); }
    if lshiftrt_si_4(U32MAX) != (U32MAX >> (4 as u32)) { abort(); }
    if ashiftrt_si_4((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_4(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_5(U32MAX) != (U32MAX << (5 as u32)) { abort(); }
    if lshiftrt_si_5(U32MAX) != (U32MAX >> (5 as u32)) { abort(); }
    if ashiftrt_si_5((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_5(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_6(U32MAX) != (U32MAX << (6 as u32)) { abort(); }
    if lshiftrt_si_6(U32MAX) != (U32MAX >> (6 as u32)) { abort(); }
    if ashiftrt_si_6((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_6(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_7(U32MAX) != (U32MAX << (7 as u32)) { abort(); }
    if lshiftrt_si_7(U32MAX) != (U32MAX >> (7 as u32)) { abort(); }
    if ashiftrt_si_7((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_7(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_8(U32MAX) != (U32MAX << (8 as u32)) { abort(); }
    if lshiftrt_si_8(U32MAX) != (U32MAX >> (8 as u32)) { abort(); }
    if ashiftrt_si_8((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_8(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_9(U32MAX) != (U32MAX << (9 as u32)) { abort(); }
    if lshiftrt_si_9(U32MAX) != (U32MAX >> (9 as u32)) { abort(); }
    if ashiftrt_si_9((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_9(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_10(U32MAX) != (U32MAX << (10 as u32)) { abort(); }
    if lshiftrt_si_10(U32MAX) != (U32MAX >> (10 as u32)) { abort(); }
    if ashiftrt_si_10((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_10(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_11(U32MAX) != (U32MAX << (11 as u32)) { abort(); }
    if lshiftrt_si_11(U32MAX) != (U32MAX >> (11 as u32)) { abort(); }
    if ashiftrt_si_11((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_11(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_12(U32MAX) != (U32MAX << (12 as u32)) { abort(); }
    if lshiftrt_si_12(U32MAX) != (U32MAX >> (12 as u32)) { abort(); }
    if ashiftrt_si_12((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_12(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_13(U32MAX) != (U32MAX << (13 as u32)) { abort(); }
    if lshiftrt_si_13(U32MAX) != (U32MAX >> (13 as u32)) { abort(); }
    if ashiftrt_si_13((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_13(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_14(U32MAX) != (U32MAX << (14 as u32)) { abort(); }
    if lshiftrt_si_14(U32MAX) != (U32MAX >> (14 as u32)) { abort(); }
    if ashiftrt_si_14((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_14(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_15(U32MAX) != (U32MAX << (15 as u32)) { abort(); }
    if lshiftrt_si_15(U32MAX) != (U32MAX >> (15 as u32)) { abort(); }
    if ashiftrt_si_15((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_15(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_16(U32MAX) != (U32MAX << (16 as u32)) { abort(); }
    if lshiftrt_si_16(U32MAX) != (U32MAX >> (16 as u32)) { abort(); }
    if ashiftrt_si_16((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_16(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_17(U32MAX) != (U32MAX << (17 as u32)) { abort(); }
    if lshiftrt_si_17(U32MAX) != (U32MAX >> (17 as u32)) { abort(); }
    if ashiftrt_si_17((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_17(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_18(U32MAX) != (U32MAX << (18 as u32)) { abort(); }
    if lshiftrt_si_18(U32MAX) != (U32MAX >> (18 as u32)) { abort(); }
    if ashiftrt_si_18((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_18(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_19(U32MAX) != (U32MAX << (19 as u32)) { abort(); }
    if lshiftrt_si_19(U32MAX) != (U32MAX >> (19 as u32)) { abort(); }
    if ashiftrt_si_19((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_19(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_20(U32MAX) != (U32MAX << (20 as u32)) { abort(); }
    if lshiftrt_si_20(U32MAX) != (U32MAX >> (20 as u32)) { abort(); }
    if ashiftrt_si_20((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_20(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_21(U32MAX) != (U32MAX << (21 as u32)) { abort(); }
    if lshiftrt_si_21(U32MAX) != (U32MAX >> (21 as u32)) { abort(); }
    if ashiftrt_si_21((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_21(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_22(U32MAX) != (U32MAX << (22 as u32)) { abort(); }
    if lshiftrt_si_22(U32MAX) != (U32MAX >> (22 as u32)) { abort(); }
    if ashiftrt_si_22((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_22(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_23(U32MAX) != (U32MAX << (23 as u32)) { abort(); }
    if lshiftrt_si_23(U32MAX) != (U32MAX >> (23 as u32)) { abort(); }
    if ashiftrt_si_23((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_23(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_24(U32MAX) != (U32MAX << (24 as u32)) { abort(); }
    if lshiftrt_si_24(U32MAX) != (U32MAX >> (24 as u32)) { abort(); }
    if ashiftrt_si_24((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_24(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_25(U32MAX) != (U32MAX << (25 as u32)) { abort(); }
    if lshiftrt_si_25(U32MAX) != (U32MAX >> (25 as u32)) { abort(); }
    if ashiftrt_si_25((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_25(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_26(U32MAX) != (U32MAX << (26 as u32)) { abort(); }
    if lshiftrt_si_26(U32MAX) != (U32MAX >> (26 as u32)) { abort(); }
    if ashiftrt_si_26((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_26(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_27(U32MAX) != (U32MAX << (27 as u32)) { abort(); }
    if lshiftrt_si_27(U32MAX) != (U32MAX >> (27 as u32)) { abort(); }
    if ashiftrt_si_27((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_27(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_28(U32MAX) != (U32MAX << (28 as u32)) { abort(); }
    if lshiftrt_si_28(U32MAX) != (U32MAX >> (28 as u32)) { abort(); }
    if ashiftrt_si_28((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_28(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_29(U32MAX) != (U32MAX << (29 as u32)) { abort(); }
    if lshiftrt_si_29(U32MAX) != (U32MAX >> (29 as u32)) { abort(); }
    if ashiftrt_si_29((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_29(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_30(U32MAX) != (U32MAX << (30 as u32)) { abort(); }
    if lshiftrt_si_30(U32MAX) != (U32MAX >> (30 as u32)) { abort(); }
    if ashiftrt_si_30((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_30(0 as i32) != (0 as i32) { abort(); }
    if ashift_si_31(U32MAX) != (U32MAX << (31 as u32)) { abort(); }
    if lshiftrt_si_31(U32MAX) != (U32MAX >> (31 as u32)) { abort(); }
    if ashiftrt_si_31((-1) as i32) != ((-1) as i32) { abort(); }
    if ashiftrt_si_31(0 as i32) != (0 as i32) { abort(); }
    exit(0);
    return 0;
}
