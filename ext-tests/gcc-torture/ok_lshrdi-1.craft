// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/lshrdi-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the 64-bit branch of the __LONG_LONG_MAX__ test is taken
// c-note: (BITS 64, the >= 32 match arms kept); <limits.h> is
// c-note: resolved by hand through that branch; data values are
// c-note: composed from 16-bit chunks (Horner * 65536) because
// c-note: literals above the i32 range are rejected (E313) even
// c-note: with a cast; variable shift amounts are cast to
// c-note: c_ulonglong; switch becomes match; successive for loops
// c-note: use distinct variables (E201).
const zext: [64]c_ulonglong = [
    ((((0x8765 as c_ulonglong) * 65536 + (0x4321 as c_ulonglong)) * 65536 + (0xfedc as c_ulonglong)) * 65536 + (0xba90 as c_ulonglong)),
    ((((0x43b2 as c_ulonglong) * 65536 + (0xa190 as c_ulonglong)) * 65536 + (0xff6e as c_ulonglong)) * 65536 + (0x5d48 as c_ulonglong)),
    ((((0x21d9 as c_ulonglong) * 65536 + (0x50c8 as c_ulonglong)) * 65536 + (0x7fb7 as c_ulonglong)) * 65536 + (0x2ea4 as c_ulonglong)),
    ((((0x10ec as c_ulonglong) * 65536 + (0xa864 as c_ulonglong)) * 65536 + (0x3fdb as c_ulonglong)) * 65536 + (0x9752 as c_ulonglong)),
    ((((0x876 as c_ulonglong) * 65536 + (0x5432 as c_ulonglong)) * 65536 + (0x1fed as c_ulonglong)) * 65536 + (0xcba9 as c_ulonglong)),
    ((((0x43b as c_ulonglong) * 65536 + (0x2a19 as c_ulonglong)) * 65536 + (0xff6 as c_ulonglong)) * 65536 + (0xe5d4 as c_ulonglong)),
    ((((0x21d as c_ulonglong) * 65536 + (0x950c as c_ulonglong)) * 65536 + (0x87fb as c_ulonglong)) * 65536 + (0x72ea as c_ulonglong)),
    ((((0x10e as c_ulonglong) * 65536 + (0xca86 as c_ulonglong)) * 65536 + (0x43fd as c_ulonglong)) * 65536 + (0xb975 as c_ulonglong)),
    ((((0x87 as c_ulonglong) * 65536 + (0x6543 as c_ulonglong)) * 65536 + (0x21fe as c_ulonglong)) * 65536 + (0xdcba as c_ulonglong)),
    ((((0x43 as c_ulonglong) * 65536 + (0xb2a1 as c_ulonglong)) * 65536 + (0x90ff as c_ulonglong)) * 65536 + (0x6e5d as c_ulonglong)),
    ((((0x21 as c_ulonglong) * 65536 + (0xd950 as c_ulonglong)) * 65536 + (0xc87f as c_ulonglong)) * 65536 + (0xb72e as c_ulonglong)),
    ((((0x10 as c_ulonglong) * 65536 + (0xeca8 as c_ulonglong)) * 65536 + (0x643f as c_ulonglong)) * 65536 + (0xdb97 as c_ulonglong)),
    ((((0x8 as c_ulonglong) * 65536 + (0x7654 as c_ulonglong)) * 65536 + (0x321f as c_ulonglong)) * 65536 + (0xedcb as c_ulonglong)),
    ((((0x4 as c_ulonglong) * 65536 + (0x3b2a as c_ulonglong)) * 65536 + (0x190f as c_ulonglong)) * 65536 + (0xf6e5 as c_ulonglong)),
    ((((0x2 as c_ulonglong) * 65536 + (0x1d95 as c_ulonglong)) * 65536 + (0xc87 as c_ulonglong)) * 65536 + (0xfb72 as c_ulonglong)),
    ((((0x1 as c_ulonglong) * 65536 + (0xeca as c_ulonglong)) * 65536 + (0x8643 as c_ulonglong)) * 65536 + (0xfdb9 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x8765 as c_ulonglong)) * 65536 + (0x4321 as c_ulonglong)) * 65536 + (0xfedc as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x43b2 as c_ulonglong)) * 65536 + (0xa190 as c_ulonglong)) * 65536 + (0xff6e as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x21d9 as c_ulonglong)) * 65536 + (0x50c8 as c_ulonglong)) * 65536 + (0x7fb7 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x10ec as c_ulonglong)) * 65536 + (0xa864 as c_ulonglong)) * 65536 + (0x3fdb as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x876 as c_ulonglong)) * 65536 + (0x5432 as c_ulonglong)) * 65536 + (0x1fed as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x43b as c_ulonglong)) * 65536 + (0x2a19 as c_ulonglong)) * 65536 + (0xff6 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x21d as c_ulonglong)) * 65536 + (0x950c as c_ulonglong)) * 65536 + (0x87fb as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x10e as c_ulonglong)) * 65536 + (0xca86 as c_ulonglong)) * 65536 + (0x43fd as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x87 as c_ulonglong)) * 65536 + (0x6543 as c_ulonglong)) * 65536 + (0x21fe as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x43 as c_ulonglong)) * 65536 + (0xb2a1 as c_ulonglong)) * 65536 + (0x90ff as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x21 as c_ulonglong)) * 65536 + (0xd950 as c_ulonglong)) * 65536 + (0xc87f as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x10 as c_ulonglong)) * 65536 + (0xeca8 as c_ulonglong)) * 65536 + (0x643f as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x8 as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)) * 65536 + (0x321f as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x4 as c_ulonglong)) * 65536 + (0x3b2a as c_ulonglong)) * 65536 + (0x190f as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x2 as c_ulonglong)) * 65536 + (0x1d95 as c_ulonglong)) * 65536 + (0xc87 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x1 as c_ulonglong)) * 65536 + (0xeca as c_ulonglong)) * 65536 + (0x8643 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x8765 as c_ulonglong)) * 65536 + (0x4321 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43b2 as c_ulonglong)) * 65536 + (0xa190 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21d9 as c_ulonglong)) * 65536 + (0x50c8 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10ec as c_ulonglong)) * 65536 + (0xa864 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x876 as c_ulonglong)) * 65536 + (0x5432 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43b as c_ulonglong)) * 65536 + (0x2a19 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21d as c_ulonglong)) * 65536 + (0x950c as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10e as c_ulonglong)) * 65536 + (0xca86 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x87 as c_ulonglong)) * 65536 + (0x6543 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43 as c_ulonglong)) * 65536 + (0xb2a1 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21 as c_ulonglong)) * 65536 + (0xd950 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10 as c_ulonglong)) * 65536 + (0xeca8 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x8 as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x4 as c_ulonglong)) * 65536 + (0x3b2a as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x2 as c_ulonglong)) * 65536 + (0x1d95 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1 as c_ulonglong)) * 65536 + (0xeca as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x8765 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43b2 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21d9 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10ec as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x876 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43b as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21d as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10e as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x87 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x43 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x21 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x10 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x8 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x4 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x2 as c_ulonglong)),
    ((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1 as c_ulonglong)),
];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn variable_shift(x: c_ulonglong, i: i32) -> c_ulonglong {
    return x >> (i as c_ulonglong);
}
fn constant_shift(var x: c_ulonglong, i: i32) -> c_ulonglong {
    match (i) {
        0 => {
            x = x >> 0;
        }
        1 => {
            x = x >> 1;
        }
        2 => {
            x = x >> 2;
        }
        3 => {
            x = x >> 3;
        }
        4 => {
            x = x >> 4;
        }
        5 => {
            x = x >> 5;
        }
        6 => {
            x = x >> 6;
        }
        7 => {
            x = x >> 7;
        }
        8 => {
            x = x >> 8;
        }
        9 => {
            x = x >> 9;
        }
        10 => {
            x = x >> 10;
        }
        11 => {
            x = x >> 11;
        }
        12 => {
            x = x >> 12;
        }
        13 => {
            x = x >> 13;
        }
        14 => {
            x = x >> 14;
        }
        15 => {
            x = x >> 15;
        }
        16 => {
            x = x >> 16;
        }
        17 => {
            x = x >> 17;
        }
        18 => {
            x = x >> 18;
        }
        19 => {
            x = x >> 19;
        }
        20 => {
            x = x >> 20;
        }
        21 => {
            x = x >> 21;
        }
        22 => {
            x = x >> 22;
        }
        23 => {
            x = x >> 23;
        }
        24 => {
            x = x >> 24;
        }
        25 => {
            x = x >> 25;
        }
        26 => {
            x = x >> 26;
        }
        27 => {
            x = x >> 27;
        }
        28 => {
            x = x >> 28;
        }
        29 => {
            x = x >> 29;
        }
        30 => {
            x = x >> 30;
        }
        31 => {
            x = x >> 31;
        }
        32 => {
            x = x >> 32;
        }
        33 => {
            x = x >> 33;
        }
        34 => {
            x = x >> 34;
        }
        35 => {
            x = x >> 35;
        }
        36 => {
            x = x >> 36;
        }
        37 => {
            x = x >> 37;
        }
        38 => {
            x = x >> 38;
        }
        39 => {
            x = x >> 39;
        }
        40 => {
            x = x >> 40;
        }
        41 => {
            x = x >> 41;
        }
        42 => {
            x = x >> 42;
        }
        43 => {
            x = x >> 43;
        }
        44 => {
            x = x >> 44;
        }
        45 => {
            x = x >> 45;
        }
        46 => {
            x = x >> 46;
        }
        47 => {
            x = x >> 47;
        }
        48 => {
            x = x >> 48;
        }
        49 => {
            x = x >> 49;
        }
        50 => {
            x = x >> 50;
        }
        51 => {
            x = x >> 51;
        }
        52 => {
            x = x >> 52;
        }
        53 => {
            x = x >> 53;
        }
        54 => {
            x = x >> 54;
        }
        55 => {
            x = x >> 55;
        }
        56 => {
            x = x >> 56;
        }
        57 => {
            x = x >> 57;
        }
        58 => {
            x = x >> 58;
        }
        59 => {
            x = x >> 59;
        }
        60 => {
            x = x >> 60;
        }
        61 => {
            x = x >> 61;
        }
        62 => {
            x = x >> 62;
        }
        63 => {
            x = x >> 63;
        }
        default => {
            abort();
        }
    }
    return x;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 64; i += 1) {
        var y: c_ulonglong = variable_shift(zext[0], i);
        if (y != zext[i]) {
            abort();
        }
    }
    for (var i2: i32 = 0; i2 < 64; i2 += 1) {
        var y2: c_ulonglong = constant_shift(zext[0], i2);
        if (y2 != zext[i2]) {
            abort();
        }
    }
    exit(0);
    return 0;
}
