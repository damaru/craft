// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-22.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the D(N) token-pasting macros are expanded by hand into
// c-note: 21 plain structs AN { x: [N]c_char }; va_arg has no SafeC
// c-note: equivalent, so foo takes the 21 structs concretely (the
// c-note: sole call passes a0 .. a72 filled with i ^ (N << 3)) and
// c-note: runs the same per-struct bar loops in order. bar's static
// c-note: lastn/lastc become var globals accessed inside unsafe;
// c-note: (char)(lastc ^ (n << 3)) is ((...) as c_char) as i32.
// c-note: A0's C zero-length array becomes [1]c_char (SafeC cannot
// c-note: index a zero-length array; the N=0 loop never runs).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
struct A0 { x: [1]c_char }
struct A1 { x: [1]c_char }
struct A2 { x: [2]c_char }
struct A3 { x: [3]c_char }
struct A4 { x: [4]c_char }
struct A5 { x: [5]c_char }
struct A6 { x: [6]c_char }
struct A7 { x: [7]c_char }
struct A8 { x: [8]c_char }
struct A9 { x: [9]c_char }
struct A10 { x: [10]c_char }
struct A11 { x: [11]c_char }
struct A12 { x: [12]c_char }
struct A13 { x: [13]c_char }
struct A14 { x: [14]c_char }
struct A15 { x: [15]c_char }
struct A16 { x: [16]c_char }
struct A31 { x: [31]c_char }
struct A32 { x: [32]c_char }
struct A35 { x: [35]c_char }
struct A72 { x: [72]c_char }
var lastn: i32 = (0 - 1);
var lastc: i32 = (0 - 1);
fn bar(n: i32, c: i32) -> void {
    unsafe {
        if (lastn != n) {
            if (lastc != lastn) {
                abort();
            }
            lastc = 0;
            lastn = n;
        }
        if (c != (((lastc ^ (n << 3))) as c_char) as i32) {
            abort();
        }
        lastc += 1;
    }
    return;
}
fn foo(size: i32, a0: A0, a1: A1, a2: A2, a3: A3, a4: A4, a5: A5, a6: A6, a7: A7, a8: A8, a9: A9, a10: A10, a11: A11, a12: A12, a13: A13, a14: A14, a15: A15, a16: A16, a31: A31, a32: A32, a35: A35, a72: A72) -> void {
    if (size != 21) {
        abort();
    }
    for (var zz0: i32 = 0; zz0 < 0; zz0 += 1) {
        bar(0, a0.x[zz0] as i32);
    }
    for (var zz1: i32 = 0; zz1 < 1; zz1 += 1) {
        bar(1, a1.x[zz1] as i32);
    }
    for (var zz2: i32 = 0; zz2 < 2; zz2 += 1) {
        bar(2, a2.x[zz2] as i32);
    }
    for (var zz3: i32 = 0; zz3 < 3; zz3 += 1) {
        bar(3, a3.x[zz3] as i32);
    }
    for (var zz4: i32 = 0; zz4 < 4; zz4 += 1) {
        bar(4, a4.x[zz4] as i32);
    }
    for (var zz5: i32 = 0; zz5 < 5; zz5 += 1) {
        bar(5, a5.x[zz5] as i32);
    }
    for (var zz6: i32 = 0; zz6 < 6; zz6 += 1) {
        bar(6, a6.x[zz6] as i32);
    }
    for (var zz7: i32 = 0; zz7 < 7; zz7 += 1) {
        bar(7, a7.x[zz7] as i32);
    }
    for (var zz8: i32 = 0; zz8 < 8; zz8 += 1) {
        bar(8, a8.x[zz8] as i32);
    }
    for (var zz9: i32 = 0; zz9 < 9; zz9 += 1) {
        bar(9, a9.x[zz9] as i32);
    }
    for (var zz10: i32 = 0; zz10 < 10; zz10 += 1) {
        bar(10, a10.x[zz10] as i32);
    }
    for (var zz11: i32 = 0; zz11 < 11; zz11 += 1) {
        bar(11, a11.x[zz11] as i32);
    }
    for (var zz12: i32 = 0; zz12 < 12; zz12 += 1) {
        bar(12, a12.x[zz12] as i32);
    }
    for (var zz13: i32 = 0; zz13 < 13; zz13 += 1) {
        bar(13, a13.x[zz13] as i32);
    }
    for (var zz14: i32 = 0; zz14 < 14; zz14 += 1) {
        bar(14, a14.x[zz14] as i32);
    }
    for (var zz15: i32 = 0; zz15 < 15; zz15 += 1) {
        bar(15, a15.x[zz15] as i32);
    }
    for (var zz16: i32 = 0; zz16 < 16; zz16 += 1) {
        bar(16, a16.x[zz16] as i32);
    }
    for (var zz17: i32 = 0; zz17 < 31; zz17 += 1) {
        bar(31, a31.x[zz17] as i32);
    }
    for (var zz18: i32 = 0; zz18 < 32; zz18 += 1) {
        bar(32, a32.x[zz18] as i32);
    }
    for (var zz19: i32 = 0; zz19 < 35; zz19 += 1) {
        bar(35, a35.x[zz19] as i32);
    }
    for (var zz20: i32 = 0; zz20 < 72; zz20 += 1) {
        bar(72, a72.x[zz20] as i32);
    }
    return;
}
fn main() -> i32 {
    var a0: A0 = A0 { x: [0 as c_char, ..] };
    var a1: A1 = A1 { x: [0 as c_char, ..] };
    var a2: A2 = A2 { x: [0 as c_char, ..] };
    var a3: A3 = A3 { x: [0 as c_char, ..] };
    var a4: A4 = A4 { x: [0 as c_char, ..] };
    var a5: A5 = A5 { x: [0 as c_char, ..] };
    var a6: A6 = A6 { x: [0 as c_char, ..] };
    var a7: A7 = A7 { x: [0 as c_char, ..] };
    var a8: A8 = A8 { x: [0 as c_char, ..] };
    var a9: A9 = A9 { x: [0 as c_char, ..] };
    var a10: A10 = A10 { x: [0 as c_char, ..] };
    var a11: A11 = A11 { x: [0 as c_char, ..] };
    var a12: A12 = A12 { x: [0 as c_char, ..] };
    var a13: A13 = A13 { x: [0 as c_char, ..] };
    var a14: A14 = A14 { x: [0 as c_char, ..] };
    var a15: A15 = A15 { x: [0 as c_char, ..] };
    var a16: A16 = A16 { x: [0 as c_char, ..] };
    var a31: A31 = A31 { x: [0 as c_char, ..] };
    var a32: A32 = A32 { x: [0 as c_char, ..] };
    var a35: A35 = A35 { x: [0 as c_char, ..] };
    var a72: A72 = A72 { x: [0 as c_char, ..] };
    for (var j0: i32 = 0; j0 < 0; j0 += 1) {
        a0.x[j0] = (j0 ^ (0 << 3)) as c_char;
    }
    for (var j1: i32 = 0; j1 < 1; j1 += 1) {
        a1.x[j1] = (j1 ^ (1 << 3)) as c_char;
    }
    for (var j2: i32 = 0; j2 < 2; j2 += 1) {
        a2.x[j2] = (j2 ^ (2 << 3)) as c_char;
    }
    for (var j3: i32 = 0; j3 < 3; j3 += 1) {
        a3.x[j3] = (j3 ^ (3 << 3)) as c_char;
    }
    for (var j4: i32 = 0; j4 < 4; j4 += 1) {
        a4.x[j4] = (j4 ^ (4 << 3)) as c_char;
    }
    for (var j5: i32 = 0; j5 < 5; j5 += 1) {
        a5.x[j5] = (j5 ^ (5 << 3)) as c_char;
    }
    for (var j6: i32 = 0; j6 < 6; j6 += 1) {
        a6.x[j6] = (j6 ^ (6 << 3)) as c_char;
    }
    for (var j7: i32 = 0; j7 < 7; j7 += 1) {
        a7.x[j7] = (j7 ^ (7 << 3)) as c_char;
    }
    for (var j8: i32 = 0; j8 < 8; j8 += 1) {
        a8.x[j8] = (j8 ^ (8 << 3)) as c_char;
    }
    for (var j9: i32 = 0; j9 < 9; j9 += 1) {
        a9.x[j9] = (j9 ^ (9 << 3)) as c_char;
    }
    for (var j10: i32 = 0; j10 < 10; j10 += 1) {
        a10.x[j10] = (j10 ^ (10 << 3)) as c_char;
    }
    for (var j11: i32 = 0; j11 < 11; j11 += 1) {
        a11.x[j11] = (j11 ^ (11 << 3)) as c_char;
    }
    for (var j12: i32 = 0; j12 < 12; j12 += 1) {
        a12.x[j12] = (j12 ^ (12 << 3)) as c_char;
    }
    for (var j13: i32 = 0; j13 < 13; j13 += 1) {
        a13.x[j13] = (j13 ^ (13 << 3)) as c_char;
    }
    for (var j14: i32 = 0; j14 < 14; j14 += 1) {
        a14.x[j14] = (j14 ^ (14 << 3)) as c_char;
    }
    for (var j15: i32 = 0; j15 < 15; j15 += 1) {
        a15.x[j15] = (j15 ^ (15 << 3)) as c_char;
    }
    for (var j16: i32 = 0; j16 < 16; j16 += 1) {
        a16.x[j16] = (j16 ^ (16 << 3)) as c_char;
    }
    for (var j17: i32 = 0; j17 < 31; j17 += 1) {
        a31.x[j17] = (j17 ^ (31 << 3)) as c_char;
    }
    for (var j18: i32 = 0; j18 < 32; j18 += 1) {
        a32.x[j18] = (j18 ^ (32 << 3)) as c_char;
    }
    for (var j19: i32 = 0; j19 < 35; j19 += 1) {
        a35.x[j19] = (j19 ^ (35 << 3)) as c_char;
    }
    for (var j20: i32 = 0; j20 < 72; j20 += 1) {
        a72.x[j20] = (j20 ^ (72 << 3)) as c_char;
    }
    foo(21, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a31, a32, a35, a72);
    exit(0);
    return 0;
}
