// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ashldi-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __LONG_LONG_MAX__ branch is resolved for 64-bit long long
// c-note: (BITS 64, the #if BITS > 32 arms kept); data values are composed
// c-note: from 16-bit chunks (Horner * 65536) because literals above the
// c-note: i32 range are rejected with E313 even with a cast; variable
// c-note: shift amounts are cast to c_ulonglong; switch becomes match;
// c-note: successive for loops use distinct variables (E201).
const data: [64]c_ulonglong = [
    ((((0x123 as c_ulonglong) * 65536 + (0x4567 as c_ulonglong)) * 65536 + (0x89ab as c_ulonglong)) * 65536 + (0xcdef as c_ulonglong)),
    ((((0x246 as c_ulonglong) * 65536 + (0x8acf as c_ulonglong)) * 65536 + (0x1357 as c_ulonglong)) * 65536 + (0x9bde as c_ulonglong)),
    ((((0x48d as c_ulonglong) * 65536 + (0x159e as c_ulonglong)) * 65536 + (0x26af as c_ulonglong)) * 65536 + (0x37bc as c_ulonglong)),
    ((((0x91a as c_ulonglong) * 65536 + (0x2b3c as c_ulonglong)) * 65536 + (0x4d5e as c_ulonglong)) * 65536 + (0x6f78 as c_ulonglong)),
    ((((0x1234 as c_ulonglong) * 65536 + (0x5678 as c_ulonglong)) * 65536 + (0x9abc as c_ulonglong)) * 65536 + (0xdef0 as c_ulonglong)),
    ((((0x2468 as c_ulonglong) * 65536 + (0xacf1 as c_ulonglong)) * 65536 + (0x3579 as c_ulonglong)) * 65536 + (0xbde0 as c_ulonglong)),
    ((((0x48d1 as c_ulonglong) * 65536 + (0x59e2 as c_ulonglong)) * 65536 + (0x6af3 as c_ulonglong)) * 65536 + (0x7bc0 as c_ulonglong)),
    ((((0x91a2 as c_ulonglong) * 65536 + (0xb3c4 as c_ulonglong)) * 65536 + (0xd5e6 as c_ulonglong)) * 65536 + (0xf780 as c_ulonglong)),
    ((((0x2345 as c_ulonglong) * 65536 + (0x6789 as c_ulonglong)) * 65536 + (0xabcd as c_ulonglong)) * 65536 + (0xef00 as c_ulonglong)),
    ((((0x468a as c_ulonglong) * 65536 + (0xcf13 as c_ulonglong)) * 65536 + (0x579b as c_ulonglong)) * 65536 + (0xde00 as c_ulonglong)),
    ((((0x8d15 as c_ulonglong) * 65536 + (0x9e26 as c_ulonglong)) * 65536 + (0xaf37 as c_ulonglong)) * 65536 + (0xbc00 as c_ulonglong)),
    ((((0x1a2b as c_ulonglong) * 65536 + (0x3c4d as c_ulonglong)) * 65536 + (0x5e6f as c_ulonglong)) * 65536 + (0x7800 as c_ulonglong)),
    ((((0x3456 as c_ulonglong) * 65536 + (0x789a as c_ulonglong)) * 65536 + (0xbcde as c_ulonglong)) * 65536 + (0xf000 as c_ulonglong)),
    ((((0x68ac as c_ulonglong) * 65536 + (0xf135 as c_ulonglong)) * 65536 + (0x79bd as c_ulonglong)) * 65536 + (0xe000 as c_ulonglong)),
    ((((0xd159 as c_ulonglong) * 65536 + (0xe26a as c_ulonglong)) * 65536 + (0xf37b as c_ulonglong)) * 65536 + (0xc000 as c_ulonglong)),
    ((((0xa2b3 as c_ulonglong) * 65536 + (0xc4d5 as c_ulonglong)) * 65536 + (0xe6f7 as c_ulonglong)) * 65536 + (0x8000 as c_ulonglong)),
    ((((0x4567 as c_ulonglong) * 65536 + (0x89ab as c_ulonglong)) * 65536 + (0xcdef as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x8acf as c_ulonglong) * 65536 + (0x1357 as c_ulonglong)) * 65536 + (0x9bde as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x159e as c_ulonglong) * 65536 + (0x26af as c_ulonglong)) * 65536 + (0x37bc as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x2b3c as c_ulonglong) * 65536 + (0x4d5e as c_ulonglong)) * 65536 + (0x6f78 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x5678 as c_ulonglong) * 65536 + (0x9abc as c_ulonglong)) * 65536 + (0xdef0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xacf1 as c_ulonglong) * 65536 + (0x3579 as c_ulonglong)) * 65536 + (0xbde0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x59e2 as c_ulonglong) * 65536 + (0x6af3 as c_ulonglong)) * 65536 + (0x7bc0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xb3c4 as c_ulonglong) * 65536 + (0xd5e6 as c_ulonglong)) * 65536 + (0xf780 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x6789 as c_ulonglong) * 65536 + (0xabcd as c_ulonglong)) * 65536 + (0xef00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xcf13 as c_ulonglong) * 65536 + (0x579b as c_ulonglong)) * 65536 + (0xde00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x9e26 as c_ulonglong) * 65536 + (0xaf37 as c_ulonglong)) * 65536 + (0xbc00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x3c4d as c_ulonglong) * 65536 + (0x5e6f as c_ulonglong)) * 65536 + (0x7800 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x789a as c_ulonglong) * 65536 + (0xbcde as c_ulonglong)) * 65536 + (0xf000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xf135 as c_ulonglong) * 65536 + (0x79bd as c_ulonglong)) * 65536 + (0xe000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xe26a as c_ulonglong) * 65536 + (0xf37b as c_ulonglong)) * 65536 + (0xc000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xc4d5 as c_ulonglong) * 65536 + (0xe6f7 as c_ulonglong)) * 65536 + (0x8000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x89ab as c_ulonglong) * 65536 + (0xcdef as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x1357 as c_ulonglong) * 65536 + (0x9bde as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x26af as c_ulonglong) * 65536 + (0x37bc as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x4d5e as c_ulonglong) * 65536 + (0x6f78 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x9abc as c_ulonglong) * 65536 + (0xdef0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x3579 as c_ulonglong) * 65536 + (0xbde0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x6af3 as c_ulonglong) * 65536 + (0x7bc0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xd5e6 as c_ulonglong) * 65536 + (0xf780 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xabcd as c_ulonglong) * 65536 + (0xef00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x579b as c_ulonglong) * 65536 + (0xde00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xaf37 as c_ulonglong) * 65536 + (0xbc00 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x5e6f as c_ulonglong) * 65536 + (0x7800 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xbcde as c_ulonglong) * 65536 + (0xf000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x79bd as c_ulonglong) * 65536 + (0xe000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xf37b as c_ulonglong) * 65536 + (0xc000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xe6f7 as c_ulonglong) * 65536 + (0x8000 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xcdef as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x9bde as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x37bc as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x6f78 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xdef0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xbde0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x7bc0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xf780 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xef00 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xde00 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xbc00 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x7800 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xf000 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xe000 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0xc000 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
    ((((0x8000 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)),
];
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn variable_shift(x: c_ulonglong, i: i32) -> c_ulonglong {
    return x << (i as c_ulonglong);
}
fn constant_shift(var x: c_ulonglong, i: i32) -> c_ulonglong {
    match (i) {
        0 => {
            x = x << 0;
        }
        1 => {
            x = x << 1;
        }
        2 => {
            x = x << 2;
        }
        3 => {
            x = x << 3;
        }
        4 => {
            x = x << 4;
        }
        5 => {
            x = x << 5;
        }
        6 => {
            x = x << 6;
        }
        7 => {
            x = x << 7;
        }
        8 => {
            x = x << 8;
        }
        9 => {
            x = x << 9;
        }
        10 => {
            x = x << 10;
        }
        11 => {
            x = x << 11;
        }
        12 => {
            x = x << 12;
        }
        13 => {
            x = x << 13;
        }
        14 => {
            x = x << 14;
        }
        15 => {
            x = x << 15;
        }
        16 => {
            x = x << 16;
        }
        17 => {
            x = x << 17;
        }
        18 => {
            x = x << 18;
        }
        19 => {
            x = x << 19;
        }
        20 => {
            x = x << 20;
        }
        21 => {
            x = x << 21;
        }
        22 => {
            x = x << 22;
        }
        23 => {
            x = x << 23;
        }
        24 => {
            x = x << 24;
        }
        25 => {
            x = x << 25;
        }
        26 => {
            x = x << 26;
        }
        27 => {
            x = x << 27;
        }
        28 => {
            x = x << 28;
        }
        29 => {
            x = x << 29;
        }
        30 => {
            x = x << 30;
        }
        31 => {
            x = x << 31;
        }
        32 => {
            x = x << 32;
        }
        33 => {
            x = x << 33;
        }
        34 => {
            x = x << 34;
        }
        35 => {
            x = x << 35;
        }
        36 => {
            x = x << 36;
        }
        37 => {
            x = x << 37;
        }
        38 => {
            x = x << 38;
        }
        39 => {
            x = x << 39;
        }
        40 => {
            x = x << 40;
        }
        41 => {
            x = x << 41;
        }
        42 => {
            x = x << 42;
        }
        43 => {
            x = x << 43;
        }
        44 => {
            x = x << 44;
        }
        45 => {
            x = x << 45;
        }
        46 => {
            x = x << 46;
        }
        47 => {
            x = x << 47;
        }
        48 => {
            x = x << 48;
        }
        49 => {
            x = x << 49;
        }
        50 => {
            x = x << 50;
        }
        51 => {
            x = x << 51;
        }
        52 => {
            x = x << 52;
        }
        53 => {
            x = x << 53;
        }
        54 => {
            x = x << 54;
        }
        55 => {
            x = x << 55;
        }
        56 => {
            x = x << 56;
        }
        57 => {
            x = x << 57;
        }
        58 => {
            x = x << 58;
        }
        59 => {
            x = x << 59;
        }
        60 => {
            x = x << 60;
        }
        61 => {
            x = x << 61;
        }
        62 => {
            x = x << 62;
        }
        63 => {
            x = x << 63;
        }
        default => {
            abort();
        }
    }
    return x;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 64; i += 1) {
        var y: c_ulonglong = variable_shift(data[0], i);
        if (y != data[i]) {
            abort();
        }
    }
    for (var i2: i32 = 0; i2 < 64; i2 += 1) {
        var y: c_ulonglong = constant_shift(data[0], i2);
        if (y != data[i2]) {
            abort();
        }
    }
    exit(0);
    return 0;
}
