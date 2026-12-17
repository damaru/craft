// source: refs/tinycc/tests/tests2/90_struct-init.c
// tags: portable c99 needs-libc
// run: ce: 1 12
// run: gs: 1 2 3 4
// run: gs2: 1 2 3 4
// run: gt: 68 65 6c 6c 6f 0 0 0 0 0 0 0 0 0 0 0 2a
// run: gu: 3 5 6 7 8 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: gu2: 3 5 6 7 8 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: gu3: 3 5 6 7 8 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: gu4: 3 5 6 7 0 5 62 6c 61 0 0 0 0 0 0 0 0 0 0 0 0 0 2c
// run: gs3: 1 2 3 4
// run: gv: 3 4 5 6 68 61 68 61 0 0 0 0 0 0 0 0 0 0 0 0 2d 2e
// run: gv2: 7 8 9 a 68 69 68 69 0 0 0 0 0 0 0 0 0 0 0 0 2f 30
// run: gv3: 7 8 9 a 68 6f 68 6f 0 0 0 0 0 0 0 0 0 0 0 0 31 32
// run: sinit16: 1 0 0 0 2 0 0 0
// run: gw: 1 2 3 4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
// run: gsu: 5 6
// run: guv: 6 5 0 0
// run: guv.b: 5
// run: guv2: 8 7 0 0
// run: guv3: 7 8 0 0
// run: gssu1: 5 0 0 0 3 0 0 0
// run: gssu2: 5 0 0 0 3 0 0 0
// run: phdr: 6 5 4 3 0 0 0 0 0 0 0 0 0 0 0 0 9 8 7 6 0 0 0 0 0 0 0 0 0 0 0 0
// run: ls: 1 2 3 4
// run: ls2: 1 2 3 4
// run: lt: 68 65 6c 6c 6f 0 0 0 0 0 0 0 0 0 0 0 2a
// run: lu: 3 5 6 7 8 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: lu1: 3 1 2 3 4 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: lu2: 3 1 2 3 4 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: ls21: 1 2 3 4
// run: lu21: 3 1 2 3 4 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: lu22: 3 1 2 3 4 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: lu3: 3 5 6 7 8 4 68 75 68 75 0 0 0 0 0 0 0 0 0 0 0 0 2b
// run: lu4: 3 5 6 7 0 5 62 6c 61 0 0 0 0 0 0 0 0 0 0 0 0 0 2c
// run: ls3: 1 2 3 4
// run: lv: 3 4 5 6 68 61 68 61 0 0 0 0 0 0 0 0 0 0 0 0 2d 2e
// run: lv2: 1 2 3 4 68 69 68 69 0 0 0 0 0 0 0 0 0 0 0 0 2f 30
// run: lv3: 7 8 9 a 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 32
// run: lt2: 0 9 9 9 43 43 43 43 42 42 42 0 0 0 0 0 1
// run: lssu1: 5 0 0 0 3 0 0 0
// run: lssu2: 5 0 0 0 3 0 0 0
// run: flow: 9 8 7 6 0 0 0 0 0 0 0 0 0 0 0 0 6 5 4 3 0 0 0 0 0 0 0 0 0 0 0 0
// run: ls4: 1 2 3 4
// run: one
// run: (0)
// run: ni
// run: four
// run: one
// run: (0)
// run: ni
// run: four
// run:  1 1 2 2
// run: mdfa glob: 30 - 3 4 5 6 7 8 3 4 5 6 7 8 3 4 5 6 7 8 9 0 0 10 0 0 97 98 99 0 0 0
// run: mdfa locl: 30 - 3 4 5 6 7 8 3 4 5 6 7 8 3 4 5 6 7 8 9 0 0 10 0 0 97 98 99 0 0 0
// run: sea_fill0: okay
// run: sea_fill1: okay
// run: sea_fill2: okay
// run: 1438
// run: test_init_struct_from_struct: 1 2 3 4 - 1 2 3 4 - 3 4 5 6
// run: test_init_bf: 1 2 3
// c-note: Flat/superfluous-brace initialisers regrouped into nested
// c-note: struct literals with identical bytes; string initialisers
// c-note: for u8 arrays become byte codes. 022 (octal) becomes 18
// c-note: (SafeC parses leading-zero literals as decimal, TI-23).
// c-note: Anonymous struct/union members flattened (SSU y/x, UV ab).
// c-note: Flex members stay [0] (W.s, SEC/SED r, never indexed);
// c-note: unions holding globals are var globals (const union
// c-note: literals need every member, E601). Wrap.func fills and
// c-note: reads go through unsafe memcpy (TI-28 pattern). Range
// c-note: initialisers concretised to final arrays (tabl/dd/m1/m2,
// c-note: lt2 overlap); computed-goto table becomes an inc match
// c-note: (fall-through counts 7..1) summing to 1438. Local struct
// c-note: S hoisted to init_s (TI-32); tst_bf unnamed bit-fields
// c-note: dropped, plain fields a/b/c kept. __FUNCTION__ literals.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");

type u8x = c_uchar;
struct empty_s { }
struct contains_empty { a: u8x, e: empty_s, b: u8x }
struct SS { a: [3]u8x, b: u8x }
struct S { a: u8x, b: u8x, c: [2]u8x }
struct T { s: [16]u8x, a: u8x }
struct U { a: u8x, s: S, b: u8x, t: T }
struct V { s: S, t: T, a: u8x }
struct W { t: V, s: [0]S }
union UU { a: u8x, b: u8x }
struct SU { u: UU, c: u8x }
struct ab_s { a: u8x, b: u8x }
union UV { ab: ab_s, s: S }
struct SSU { y: i32, x: i32 }
union in6_u { u6_addr8: [16]u8x, u6_addr16: [8]c_ushort }
struct in6_addr { u: in6_u }
struct flowi6 { saddr: in6_addr, daddr: in6_addr }
struct pkthdr { daddr: in6_addr, saddr: in6_addr }
struct Wrap { func: ptr void }
struct SEA { i: i32, j: i32, k: i32, l: i32 }
struct SEB { a: SEA, r: [1]i32 }
struct SEC { a: SEA, r: [0]i32 }
struct SED { a: SEA, r: [0]i32 }
struct init_s { x: i32, y: i32 }
struct tstbf { a: c_uint, b: c_uint, c: c_uint }
const ce: contains_empty = contains_empty { a: 1, e: empty_s { }, b: 18 };
const gs: S = S { a: 1, b: 2, c: [3, 4] };
const gs2: S = S { a: 1, b: 2, c: [3, 4] };
const gt: T = T { s: [104, 101, 108, 108, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 42 };
const gu: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
const gu2: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
const gu3: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
const gu4: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 0] }, b: 5, t: T { s: [98, 108, 97, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 44 } };
const gs3: S = S { a: 1, b: 2, c: [3, 4] };
const gv: V = V { s: S { a: 3, b: 4, c: [5, 6] }, t: T { s: [104, 97, 104, 97, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 45 }, a: 46 };
const gv2: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: T { s: [104, 105, 104, 105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 47 }, a: 48 };
const gv3: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: T { s: [104, 111, 104, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 49 }, a: 50 };
const sinit16: [2]SS = [SS { a: [1, 0, 0], b: 0 }, SS { a: [2, 0, 0], b: 0 }];
const gw: W = W { t: V { s: S { a: 1, b: 2, c: [3, 4] }, t: T { s: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 0 }, a: 0 }, s: [] };
var gsu: SU = SU { u: UU { a: 5 }, c: 6 };
var guv: UV = UV { ab: ab_s { a: 6, b: 5 } };
var guv2: UV = UV { ab: ab_s { a: 8, b: 7 } };
var guv3: UV = UV { ab: ab_s { a: 7, b: 8 } };
const gssu1: SSU = SSU { y: 5, x: 3 };
const gssu2: SSU = SSU { y: 5, x: 3 };
var phdr: pkthdr = pkthdr { daddr: in6_addr { u: in6_u { u6_addr8: [6, 5, 4, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] } }, saddr: in6_addr { u: in6_u { u6_addr8: [9, 8, 7, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] } } };
var global_wrap: [2]Wrap = [Wrap { func: null }, Wrap { func: null }];
var inc_counter: i32 = 0;
var sea_i: i32 = 0;
const tstbf_arr: [1]tstbf = [tstbf { a: 1 as c_uint, b: 2 as c_uint, c: 3 as c_uint }];
type fptrv = () -> void;
fn inc_global() -> void {
    unsafe { inc_counter += 1; }
}
fn print_(name: str, p: ptr c_uchar, size: c_long) -> void {
    io.printf("%s:", name);
    var pp: ptr c_uchar = p;
    var sz: c_long = size;
    while (sz != (0 as c_long)) {
        sz -= (1 as c_long);
        unsafe {
            io.printf(" %x", (*pp) as c_uint);
            pp = pp + 1;
        }
    }
    io.printf("\n");
}
fn foo(w: ptr W, phdr_: ptr pkthdr) -> void {
    var ws: S = S { a: 0, b: 0, c: [0, 0] };
    unsafe { ws = (*w).t.s; }
    var ph: pkthdr = pkthdr { daddr: in6_addr { u: in6_u { u6_addr8: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] } }, saddr: in6_addr { u: in6_u { u6_addr8: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] } } };
    unsafe { ph = *phdr_; }
    var ls: S = S { a: 1, b: 2, c: [3, 4] };
    var ls2: S = S { a: 1, b: 2, c: [3, 4] };
    var lt: T = T { s: [104, 101, 108, 108, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 42 };
    var lu: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var lu1: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var lu2: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var ls21: S = ls;
    var lu21: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var lu22: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var lu3: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 43 } };
    var lu4: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 0] }, b: 5, t: T { s: [98, 108, 97, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 44 } };
    var ls3: S = S { a: 1, b: 2, c: [3, 4] };
    var lv: V = V { s: S { a: 3, b: 4, c: [5, 6] }, t: T { s: [104, 97, 104, 97, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 45 }, a: 46 };
    var lv2: V = V { s: ws, t: T { s: [104, 105, 104, 105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 47 }, a: 48 };
    var wt: T = T { s: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], a: 0 };
    unsafe { wt = (*w).t.t; }
    var lv3: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: wt, a: 50 };
    var flow: flowi6 = flowi6 { saddr: ph.saddr, daddr: ph.daddr };
    var lt2: T = T { s: [0, 9, 9, 9, 67, 67, 67, 67, 66, 66, 66, 0, 0, 0, 0, 0], a: 1 };
    var lssu1: SSU = SSU { y: 5, x: 3 };
    var lssu2: SSU = SSU { y: 5, x: 3 };
    var ls4: S = S { a: 1, b: 2, c: [3, 4] };
    print_("ls", (&ls) as ptr c_uchar, sizeof(S) as c_long);
    print_("ls2", (&ls2) as ptr c_uchar, sizeof(S) as c_long);
    print_("lt", (&lt) as ptr c_uchar, sizeof(T) as c_long);
    print_("lu", (&lu) as ptr c_uchar, sizeof(U) as c_long);
    print_("lu1", (&lu1) as ptr c_uchar, sizeof(U) as c_long);
    print_("lu2", (&lu2) as ptr c_uchar, sizeof(U) as c_long);
    print_("ls21", (&ls21) as ptr c_uchar, sizeof(S) as c_long);
    print_("lu21", (&lu21) as ptr c_uchar, sizeof(U) as c_long);
    print_("lu22", (&lu22) as ptr c_uchar, sizeof(U) as c_long);
    print_("lu3", (&lu3) as ptr c_uchar, sizeof(U) as c_long);
    print_("lu4", (&lu4) as ptr c_uchar, sizeof(U) as c_long);
    print_("ls3", (&ls3) as ptr c_uchar, sizeof(S) as c_long);
    print_("lv", (&lv) as ptr c_uchar, sizeof(V) as c_long);
    print_("lv2", (&lv2) as ptr c_uchar, sizeof(V) as c_long);
    print_("lv3", (&lv3) as ptr c_uchar, sizeof(V) as c_long);
    print_("lt2", (&lt2) as ptr c_uchar, sizeof(T) as c_long);
    print_("lssu1", (&lssu1) as ptr c_uchar, sizeof(SSU) as c_long);
    print_("lssu2", (&lssu2) as ptr c_uchar, sizeof(SSU) as c_long);
    print_("flow", (&flow) as ptr c_uchar, sizeof(flowi6) as c_long);
    print_("ls4", (&ls4) as ptr c_uchar, sizeof(S) as c_long);
}
fn test_compound_with_relocs() -> void {
    var local_wrap: [2]Wrap = [Wrap { func: null }, Wrap { func: null }];
    unsafe {
        global_wrap[0].func = (&inc_global) as ptr void;
        global_wrap[1].func = (&inc_global) as ptr void;
        local_wrap[0].func = (&inc_global) as ptr void;
        local_wrap[1].func = (&inc_global) as ptr void;
    }
    var p: fptrv = inc_global;
    unsafe {
        var m0: ptr void = cs.memcpy((&p) as ptr void, (&global_wrap[0].func) as ptr const void, sizeof(typeof(p)));
        p();
        var m1: ptr void = cs.memcpy((&p) as ptr void, (&global_wrap[1].func) as ptr const void, sizeof(typeof(p)));
        p();
        var m2: ptr void = cs.memcpy((&p) as ptr void, (&local_wrap[0].func) as ptr const void, sizeof(typeof(p)));
        p();
        var m3: ptr void = cs.memcpy((&p) as ptr void, (&local_wrap[1].func) as ptr const void, sizeof(typeof(p)));
        p();
    }
}
fn sys_ni() -> void { io.printf("ni\n"); }
fn sys_one() -> void { io.printf("one\n"); }
fn sys_two() -> void { io.printf("two\n"); }
fn sys_three() -> void { io.printf("three\n"); }
fn sys_four() -> void { io.printf("four\n"); }
fn test_multi_relocs() -> void {
    var tabl1: [4]fptrv = [sys_one, null, sys_ni, sys_four];
    var tabl2: [4]fptrv = [sys_one, null, sys_ni, sys_four];
    var i: i32 = 0;
    for (i = 0; i < 4; i += 1) {
        if (tabl1[i] == null) {
            io.printf("(0)\n");
        } else {
            tabl1[i]();
        }
    }
    for (i = 0; i < 4; i += 1) {
        if (tabl2[i] == null) {
            io.printf("(0)\n");
        } else {
            tabl2[i]();
        }
    }
    var dd: [4]i32 = [1, 1, 2, 2];
    for (i = 0; i < 4; i += 1) {
        io.printf(" %d", dd[i]);
    }
    io.printf("\n");
    var m1: [5][2][3]i32 = [[[3, 4, 5], [6, 7, 8]], [[3, 4, 5], [6, 7, 8]], [[3, 4, 5], [6, 7, 8]], [[9, 0, 0], [10, 0, 0]], [[97, 98, 99], [0, 0, 0]]];
    var m2: [5][2][3]i32 = [[[3, 4, 5], [6, 7, 8]], [[3, 4, 5], [6, 7, 8]], [[3, 4, 5], [6, 7, 8]], [[9, 0, 0], [10, 0, 0]], [[97, 98, 99], [0, 0, 0]]];
    var g: i32 = 2;
    var j: i32 = 0;
    var k: i32 = 0;
    while (g != 0) {
        g -= 1;
        if (g == 1) {
            io.printf("mdfa %s: %d -", "glob", sizeof(typeof(m1)) as i32);
            for (i = 0; i < 5; i += 1) {
                for (j = 0; j < 2; j += 1) {
                    for (k = 0; k < 3; k += 1) {
                        io.printf(" %d", m1[i][j][k]);
                    }
                }
            }
        } else {
            io.printf("mdfa %s: %d -", "locl", sizeof(typeof(m2)) as i32);
            for (i = 0; i < 5; i += 1) {
                for (j = 0; j < 2; j += 1) {
                    for (k = 0; k < 3; k += 1) {
                        io.printf(" %d", m2[i][j][k]);
                    }
                }
            }
        }
        io.printf("\n");
    }
}
fn test_init_ranges() -> void {
    var c: i32 = 0;
    var i: i32 = 0;
    for (i = 0; i < 256; i += 1) {
        var inc: i32 = 0;
        if (i == 92) {
            inc = 5;
        } else if (i == 34) {
            inc = 4;
        } else if (i < 32 || i == 127 || (i >= 128 && i <= 191) || i >= 248) {
            inc = 7;
        } else if (i >= 32 && i <= 126) {
            inc = 6;
        } else if (i >= 192 && i <= 223) {
            inc = 3;
        } else if (i >= 224 && i <= 239) {
            inc = 2;
        } else if (i >= 240 && i <= 247) {
            inc = 1;
        }
        c += inc;
    }
    io.printf("%d\n", c);
}
fn test_correct_filling(x: ptr SEA) -> void {
    var xi: i32 = 0;
    var xj: i32 = 0;
    var xk: i32 = 0;
    var xl: i32 = 0;
    var idx: i32 = 0;
    unsafe {
        xi = (*x).i;
        xj = (*x).j;
        xk = (*x).k;
        xl = (*x).l;
        idx = sea_i;
    }
    if (xi != 0 || xj != 5 || xk != 0 || xl != 0) {
        io.printf("sea_fill%d: wrong\n", idx);
    } else {
        io.printf("sea_fill%d: okay\n", idx);
    }
    unsafe { sea_i += 1; }
}
fn test_zero_init() -> void {
    var b: SEB = SEB { a: SEA { i: 0, j: 5, k: 0, l: 0 }, r: [0] };
    var c: SEC = SEC { a: SEA { i: 0, j: 5, k: 0, l: 0 }, r: [] };
    var d: SED = SED { a: SEA { i: 0, j: 5, k: 0, l: 0 }, r: [] };
    test_correct_filling((&b.a) as ptr SEA);
    test_correct_filling((&c.a) as ptr SEA);
    test_correct_filling((&d.a) as ptr SEA);
}
fn test_init_struct_from_struct() -> void {
    var i: i32 = 0;
    var a: init_s = init_s { x: 1, y: 2 };
    var b: init_s = init_s { x: 3, y: 4 };
    var c: [2]init_s = [a, b];
    i += 1;
    var d0x: i32 = i;
    i += 1;
    var d0y: i32 = i;
    i += 1;
    var d1x: i32 = i;
    i += 1;
    var d1y: i32 = i;
    var d: [2]init_s = [init_s { x: d0x, y: d0y }, init_s { x: d1x, y: d1y }];
    var e: [2]init_s = [b, init_s { x: 5, y: 6 }];
    io.printf("%s: %d %d %d %d - %d %d %d %d - %d %d %d %d\n", "test_init_struct_from_struct", c[0].x, c[0].y, c[1].x, c[1].y, d[0].x, d[0].y, d[1].x, d[1].y, e[0].x, e[0].y, e[1].x, e[1].y);
}
fn test_init_bf() -> void {
    io.printf("%s: %d %d %d\n", "test_init_bf", tstbf_arr[0].a as i32, tstbf_arr[0].b as i32, tstbf_arr[0].c as i32);
}
fn main() -> i32 {
    print_("ce", (&ce) as ptr c_uchar, sizeof(contains_empty) as c_long);
    print_("gs", (&gs) as ptr c_uchar, sizeof(S) as c_long);
    print_("gs2", (&gs2) as ptr c_uchar, sizeof(S) as c_long);
    print_("gt", (&gt) as ptr c_uchar, sizeof(T) as c_long);
    print_("gu", (&gu) as ptr c_uchar, sizeof(U) as c_long);
    print_("gu2", (&gu2) as ptr c_uchar, sizeof(U) as c_long);
    print_("gu3", (&gu3) as ptr c_uchar, sizeof(U) as c_long);
    print_("gu4", (&gu4) as ptr c_uchar, sizeof(U) as c_long);
    print_("gs3", (&gs3) as ptr c_uchar, sizeof(S) as c_long);
    print_("gv", (&gv) as ptr c_uchar, sizeof(V) as c_long);
    print_("gv2", (&gv2) as ptr c_uchar, sizeof(V) as c_long);
    print_("gv3", (&gv3) as ptr c_uchar, sizeof(V) as c_long);
    print_("sinit16", (&sinit16[0]) as ptr c_uchar, sizeof(typeof(sinit16)) as c_long);
    print_("gw", (&gw) as ptr c_uchar, sizeof(W) as c_long);
    unsafe { print_("gsu", (&gsu) as ptr c_uchar, sizeof(SU) as c_long); }
    unsafe { print_("guv", (&guv) as ptr c_uchar, sizeof(UV) as c_long); }
    unsafe { print_("guv.b", (&guv.ab.b) as ptr c_uchar, (1 as c_long)); }
    unsafe { print_("guv2", (&guv2) as ptr c_uchar, sizeof(UV) as c_long); }
    unsafe { print_("guv3", (&guv3) as ptr c_uchar, sizeof(UV) as c_long); }
    print_("gssu1", (&gssu1) as ptr c_uchar, sizeof(SSU) as c_long);
    print_("gssu2", (&gssu2) as ptr c_uchar, sizeof(SSU) as c_long);
    unsafe { print_("phdr", (&phdr) as ptr c_uchar, sizeof(pkthdr) as c_long); }
    unsafe { foo((&gw) as ptr W, (&phdr) as ptr pkthdr); }
    test_compound_with_relocs();
    test_multi_relocs();
    test_zero_init();
    test_init_ranges();
    test_init_struct_from_struct();
    test_init_bf();
    return 0;
}
