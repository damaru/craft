// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ashrdi-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __LONG_LONG_MAX__ branch is resolved for 64-bit long long
// c-note: (BITS 64, the #if BITS > 32 arms kept); table values are composed
// c-note: from 16-bit chunks (Horner * 65536) and cast to c_longlong
// c-note: because literals above the i32 range are rejected with E313
// c-note: even with a cast; variable shift amounts are cast to
// c-note: c_longlong; switch becomes match; successive for loops use
// c-note: distinct variables (E201).
const zext: [64]c_longlong = [
    (((((0x7654 as c_ulonglong) * 65536 + (0x321f as c_ulonglong)) * 65536 + (0xedcb as c_ulonglong)) * 65536 + (0xa980 as c_ulonglong)) as c_longlong),
    (((((0x3b2a as c_ulonglong) * 65536 + (0x190f as c_ulonglong)) * 65536 + (0xf6e5 as c_ulonglong)) * 65536 + (0xd4c0 as c_ulonglong)) as c_longlong),
    (((((0x1d95 as c_ulonglong) * 65536 + (0xc87 as c_ulonglong)) * 65536 + (0xfb72 as c_ulonglong)) * 65536 + (0xea60 as c_ulonglong)) as c_longlong),
    (((((0xeca as c_ulonglong) * 65536 + (0x8643 as c_ulonglong)) * 65536 + (0xfdb9 as c_ulonglong)) * 65536 + (0x7530 as c_ulonglong)) as c_longlong),
    (((((0x765 as c_ulonglong) * 65536 + (0x4321 as c_ulonglong)) * 65536 + (0xfedc as c_ulonglong)) * 65536 + (0xba98 as c_ulonglong)) as c_longlong),
    (((((0x3b2 as c_ulonglong) * 65536 + (0xa190 as c_ulonglong)) * 65536 + (0xff6e as c_ulonglong)) * 65536 + (0x5d4c as c_ulonglong)) as c_longlong),
    (((((0x1d9 as c_ulonglong) * 65536 + (0x50c8 as c_ulonglong)) * 65536 + (0x7fb7 as c_ulonglong)) * 65536 + (0x2ea6 as c_ulonglong)) as c_longlong),
    (((((0xec as c_ulonglong) * 65536 + (0xa864 as c_ulonglong)) * 65536 + (0x3fdb as c_ulonglong)) * 65536 + (0x9753 as c_ulonglong)) as c_longlong),
    (((((0x76 as c_ulonglong) * 65536 + (0x5432 as c_ulonglong)) * 65536 + (0x1fed as c_ulonglong)) * 65536 + (0xcba9 as c_ulonglong)) as c_longlong),
    (((((0x3b as c_ulonglong) * 65536 + (0x2a19 as c_ulonglong)) * 65536 + (0xff6 as c_ulonglong)) * 65536 + (0xe5d4 as c_ulonglong)) as c_longlong),
    (((((0x1d as c_ulonglong) * 65536 + (0x950c as c_ulonglong)) * 65536 + (0x87fb as c_ulonglong)) * 65536 + (0x72ea as c_ulonglong)) as c_longlong),
    (((((0xe as c_ulonglong) * 65536 + (0xca86 as c_ulonglong)) * 65536 + (0x43fd as c_ulonglong)) * 65536 + (0xb975 as c_ulonglong)) as c_longlong),
    (((((0x7 as c_ulonglong) * 65536 + (0x6543 as c_ulonglong)) * 65536 + (0x21fe as c_ulonglong)) * 65536 + (0xdcba as c_ulonglong)) as c_longlong),
    (((((0x3 as c_ulonglong) * 65536 + (0xb2a1 as c_ulonglong)) * 65536 + (0x90ff as c_ulonglong)) * 65536 + (0x6e5d as c_ulonglong)) as c_longlong),
    (((((0x1 as c_ulonglong) * 65536 + (0xd950 as c_ulonglong)) * 65536 + (0xc87f as c_ulonglong)) * 65536 + (0xb72e as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0xeca8 as c_ulonglong)) * 65536 + (0x643f as c_ulonglong)) * 65536 + (0xdb97 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x7654 as c_ulonglong)) * 65536 + (0x321f as c_ulonglong)) * 65536 + (0xedcb as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x3b2a as c_ulonglong)) * 65536 + (0x190f as c_ulonglong)) * 65536 + (0xf6e5 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x1d95 as c_ulonglong)) * 65536 + (0xc87 as c_ulonglong)) * 65536 + (0xfb72 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0xeca as c_ulonglong)) * 65536 + (0x8643 as c_ulonglong)) * 65536 + (0xfdb9 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x765 as c_ulonglong)) * 65536 + (0x4321 as c_ulonglong)) * 65536 + (0xfedc as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x3b2 as c_ulonglong)) * 65536 + (0xa190 as c_ulonglong)) * 65536 + (0xff6e as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x1d9 as c_ulonglong)) * 65536 + (0x50c8 as c_ulonglong)) * 65536 + (0x7fb7 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0xec as c_ulonglong)) * 65536 + (0xa864 as c_ulonglong)) * 65536 + (0x3fdb as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x76 as c_ulonglong)) * 65536 + (0x5432 as c_ulonglong)) * 65536 + (0x1fed as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x3b as c_ulonglong)) * 65536 + (0x2a19 as c_ulonglong)) * 65536 + (0xff6 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x1d as c_ulonglong)) * 65536 + (0x950c as c_ulonglong)) * 65536 + (0x87fb as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0xe as c_ulonglong)) * 65536 + (0xca86 as c_ulonglong)) * 65536 + (0x43fd as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x7 as c_ulonglong)) * 65536 + (0x6543 as c_ulonglong)) * 65536 + (0x21fe as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x3 as c_ulonglong)) * 65536 + (0xb2a1 as c_ulonglong)) * 65536 + (0x90ff as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x1 as c_ulonglong)) * 65536 + (0xd950 as c_ulonglong)) * 65536 + (0xc87f as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xeca8 as c_ulonglong)) * 65536 + (0x643f as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)) * 65536 + (0x321f as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b2a as c_ulonglong)) * 65536 + (0x190f as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d95 as c_ulonglong)) * 65536 + (0xc87 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xeca as c_ulonglong)) * 65536 + (0x8643 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x765 as c_ulonglong)) * 65536 + (0x4321 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b2 as c_ulonglong)) * 65536 + (0xa190 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d9 as c_ulonglong)) * 65536 + (0x50c8 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xec as c_ulonglong)) * 65536 + (0xa864 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x76 as c_ulonglong)) * 65536 + (0x5432 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b as c_ulonglong)) * 65536 + (0x2a19 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d as c_ulonglong)) * 65536 + (0x950c as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xe as c_ulonglong)) * 65536 + (0xca86 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x7 as c_ulonglong)) * 65536 + (0x6543 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3 as c_ulonglong)) * 65536 + (0xb2a1 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1 as c_ulonglong)) * 65536 + (0xd950 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xeca8 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b2a as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d95 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xeca as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x765 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b2 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d9 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xec as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x76 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3b as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1d as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0xe as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x7 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x3 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x1 as c_ulonglong)) as c_longlong),
    (((((0x0 as c_ulonglong) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) * 65536 + (0x0 as c_ulonglong)) as c_longlong),
];
const sext: [64]c_longlong = [
    (((((0x8edc as c_ulonglong) * 65536 + (0xba9f as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)) * 65536 + (0x3210 as c_ulonglong)) as c_longlong),
    (((((0xc76e as c_ulonglong) * 65536 + (0x5d4f as c_ulonglong)) * 65536 + (0xbb2a as c_ulonglong)) * 65536 + (0x1908 as c_ulonglong)) as c_longlong),
    (((((0xe3b7 as c_ulonglong) * 65536 + (0x2ea7 as c_ulonglong)) * 65536 + (0xdd95 as c_ulonglong)) * 65536 + (0xc84 as c_ulonglong)) as c_longlong),
    (((((0xf1db as c_ulonglong) * 65536 + (0x9753 as c_ulonglong)) * 65536 + (0xeeca as c_ulonglong)) * 65536 + (0x8642 as c_ulonglong)) as c_longlong),
    (((((0xf8ed as c_ulonglong) * 65536 + (0xcba9 as c_ulonglong)) * 65536 + (0xf765 as c_ulonglong)) * 65536 + (0x4321 as c_ulonglong)) as c_longlong),
    (((((0xfc76 as c_ulonglong) * 65536 + (0xe5d4 as c_ulonglong)) * 65536 + (0xfbb2 as c_ulonglong)) * 65536 + (0xa190 as c_ulonglong)) as c_longlong),
    (((((0xfe3b as c_ulonglong) * 65536 + (0x72ea as c_ulonglong)) * 65536 + (0x7dd9 as c_ulonglong)) * 65536 + (0x50c8 as c_ulonglong)) as c_longlong),
    (((((0xff1d as c_ulonglong) * 65536 + (0xb975 as c_ulonglong)) * 65536 + (0x3eec as c_ulonglong)) * 65536 + (0xa864 as c_ulonglong)) as c_longlong),
    (((((0xff8e as c_ulonglong) * 65536 + (0xdcba as c_ulonglong)) * 65536 + (0x9f76 as c_ulonglong)) * 65536 + (0x5432 as c_ulonglong)) as c_longlong),
    (((((0xffc7 as c_ulonglong) * 65536 + (0x6e5d as c_ulonglong)) * 65536 + (0x4fbb as c_ulonglong)) * 65536 + (0x2a19 as c_ulonglong)) as c_longlong),
    (((((0xffe3 as c_ulonglong) * 65536 + (0xb72e as c_ulonglong)) * 65536 + (0xa7dd as c_ulonglong)) * 65536 + (0x950c as c_ulonglong)) as c_longlong),
    (((((0xfff1 as c_ulonglong) * 65536 + (0xdb97 as c_ulonglong)) * 65536 + (0x53ee as c_ulonglong)) * 65536 + (0xca86 as c_ulonglong)) as c_longlong),
    (((((0xfff8 as c_ulonglong) * 65536 + (0xedcb as c_ulonglong)) * 65536 + (0xa9f7 as c_ulonglong)) * 65536 + (0x6543 as c_ulonglong)) as c_longlong),
    (((((0xfffc as c_ulonglong) * 65536 + (0x76e5 as c_ulonglong)) * 65536 + (0xd4fb as c_ulonglong)) * 65536 + (0xb2a1 as c_ulonglong)) as c_longlong),
    (((((0xfffe as c_ulonglong) * 65536 + (0x3b72 as c_ulonglong)) * 65536 + (0xea7d as c_ulonglong)) * 65536 + (0xd950 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0x1db9 as c_ulonglong)) * 65536 + (0x753e as c_ulonglong)) * 65536 + (0xeca8 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0x8edc as c_ulonglong)) * 65536 + (0xba9f as c_ulonglong)) * 65536 + (0x7654 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xc76e as c_ulonglong)) * 65536 + (0x5d4f as c_ulonglong)) * 65536 + (0xbb2a as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xe3b7 as c_ulonglong)) * 65536 + (0x2ea7 as c_ulonglong)) * 65536 + (0xdd95 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xf1db as c_ulonglong)) * 65536 + (0x9753 as c_ulonglong)) * 65536 + (0xeeca as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xf8ed as c_ulonglong)) * 65536 + (0xcba9 as c_ulonglong)) * 65536 + (0xf765 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfc76 as c_ulonglong)) * 65536 + (0xe5d4 as c_ulonglong)) * 65536 + (0xfbb2 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfe3b as c_ulonglong)) * 65536 + (0x72ea as c_ulonglong)) * 65536 + (0x7dd9 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xff1d as c_ulonglong)) * 65536 + (0xb975 as c_ulonglong)) * 65536 + (0x3eec as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xff8e as c_ulonglong)) * 65536 + (0xdcba as c_ulonglong)) * 65536 + (0x9f76 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffc7 as c_ulonglong)) * 65536 + (0x6e5d as c_ulonglong)) * 65536 + (0x4fbb as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffe3 as c_ulonglong)) * 65536 + (0xb72e as c_ulonglong)) * 65536 + (0xa7dd as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfff1 as c_ulonglong)) * 65536 + (0xdb97 as c_ulonglong)) * 65536 + (0x53ee as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfff8 as c_ulonglong)) * 65536 + (0xedcb as c_ulonglong)) * 65536 + (0xa9f7 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfffc as c_ulonglong)) * 65536 + (0x76e5 as c_ulonglong)) * 65536 + (0xd4fb as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xfffe as c_ulonglong)) * 65536 + (0x3b72 as c_ulonglong)) * 65536 + (0xea7d as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0x1db9 as c_ulonglong)) * 65536 + (0x753e as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0x8edc as c_ulonglong)) * 65536 + (0xba9f as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xc76e as c_ulonglong)) * 65536 + (0x5d4f as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xe3b7 as c_ulonglong)) * 65536 + (0x2ea7 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xf1db as c_ulonglong)) * 65536 + (0x9753 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xf8ed as c_ulonglong)) * 65536 + (0xcba9 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfc76 as c_ulonglong)) * 65536 + (0xe5d4 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfe3b as c_ulonglong)) * 65536 + (0x72ea as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xff1d as c_ulonglong)) * 65536 + (0xb975 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xff8e as c_ulonglong)) * 65536 + (0xdcba as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffc7 as c_ulonglong)) * 65536 + (0x6e5d as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffe3 as c_ulonglong)) * 65536 + (0xb72e as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfff1 as c_ulonglong)) * 65536 + (0xdb97 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfff8 as c_ulonglong)) * 65536 + (0xedcb as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfffc as c_ulonglong)) * 65536 + (0x76e5 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfffe as c_ulonglong)) * 65536 + (0x3b72 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0x1db9 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0x8edc as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xc76e as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xe3b7 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xf1db as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xf8ed as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfc76 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfe3b as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xff1d as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xff8e as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffc7 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffe3 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfff1 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfff8 as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfffc as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xfffe as c_ulonglong)) as c_longlong),
    (((((0xffff as c_ulonglong) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) * 65536 + (0xffff as c_ulonglong)) as c_longlong),
];
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn variable_shift(x: c_longlong, i: i32) -> c_longlong {
    return x >> (i as c_longlong);
}
fn constant_shift(var x: c_longlong, i: i32) -> c_longlong {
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
        var y: c_longlong = variable_shift(zext[0], i);
        if (y != zext[i]) {
            abort();
        }
    }
    for (var i2: i32 = 0; i2 < 64; i2 += 1) {
        var y: c_longlong = variable_shift(sext[0], i2);
        if (y != sext[i2]) {
            abort();
        }
    }
    for (var i3: i32 = 0; i3 < 64; i3 += 1) {
        var y: c_longlong = constant_shift(zext[0], i3);
        if (y != zext[i3]) {
            abort();
        }
    }
    for (var i4: i32 = 0; i4 < 64; i4 += 1) {
        var y: c_longlong = constant_shift(sext[0], i4);
        if (y != sext[i4]) {
            abort();
        }
    }
    exit(0);
    return 0;
}
