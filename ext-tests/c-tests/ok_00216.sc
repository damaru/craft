// source: refs/c-testsuite/tests/single-exec/00216.c
// tags: portable needs-libc needs-cpp
// review: ok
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
// run: flow: 9 8 7 6 0 0 0 0 0 0 0 0 0 0 0 0 6 5 4 3 0 0 0 0 0 0 0 0 0 0 0 0
// run: one
// run: two
// run: three
// run: sea_fill0: okay
// run: sea_fill1: okay
// run: sea_fill2: okay
// c-note: the typedef u8 is the prelude's 8-bit unsigned u8, so the C type
// alias is not redeclared; the anonymous typedef struct {} empty_s becomes
// the named struct empty_s; the string initialisers "hello", "huhu",
// "haha", "hihi", "hoho" and "bla" become explicit u8 arrays with .. doing
// the zero fill, and the optional, superfluous and nested braces of the
// original initialisers are written out; gu4's {5,6,7,} sets s.c to
// [7, 0]; the flexible array members struct S s[] and int r[] become [0]S
// and [0]i32, and gw's s initializer {1,2,3,4,5} is dropped because the
// zero-length member has no room and C's sizeof excludes it; the unnamed
// struct member of union UV becomes the named type AnonAB in the field
// anon, so guv.b reads guv.anon.b; the anonymous union of in6_addr becomes
// the named union In6AddrU; the print(x) macro stringifies x, so each call
// becomes print_ with the name spelled out as a str, the address as
// ptr const u8 and sizeof(T); print_'s const char *name parameter becomes
// str and its long size parameter becomes usize, so the literals and the
// sizeof results pass directly, and p and size are var parameters since
// print_ advances them; the overlapping range initialisers of lt2 are
// folded into the explicit array they produce; the const fptr table with
// its [0 ... 2] range initializer becomes the var table holding the last
// writers, since a const cannot hold a function reference and SafeC has no
// range initialisers; the sizeof(table)/sizeof(table[0]) loop bound is the
// constant 3; the function-static i of test_correct_filling becomes the
// file-level seaI; foo's local phdr is named phdrLocal, since a local
// cannot shadow the global phdr; the #if 1 around foo keeps its body
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
struct empty_s { }
struct contains_empty { a: u8, empty: empty_s, b: u8 }
struct SS { a: [3]u8, b: u8 }
struct S { a: u8, b: u8, c: [2]u8 }
struct T { s: [16]u8, a: u8 }
struct U { a: u8, s: S, b: u8, t: T }
struct V { s: S, t: T, a: u8 }
struct W { t: V, s: [0]S }
union UU { a: u8, b: u8 }
struct SU { u: UU, c: u8 }
struct AnonAB { a: u8, b: u8 }
union UV { anon: AnonAB, s: S }
union In6AddrU { u6_addr8: [16]u8, u6_addr16: [8]c_ushort }
struct in6_addr { u: In6AddrU }
struct flowi6 { saddr: in6_addr, daddr: in6_addr }
struct pkthdr { daddr: in6_addr, saddr: in6_addr }
struct Wrap { func: ptr void }
struct SEA { i: i32, j: i32, k: i32, l: i32 }
struct SEB { a: SEA, r: [1]i32 }
struct SEC { a: SEA, r: [0]i32 }
struct SED { a: SEA, r: [0]i32 }
var ce: contains_empty = contains_empty { a: 1, empty: empty_s { }, b: 18 };
var sinit16: [2]SS = [ SS { a: [1, ..] }, SS { a: [2, ..] } ];
var gs: S = S { a: 1, b: 2, c: [3, 4] };
var gs2: S = S { a: 1, b: 2, c: [3, 4] };
var gt: T = T { s: [104, 101, 108, 108, 111, ..], a: 42 };
var gu: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
var gu2: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
var gu3: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
var gu4: U = U { a: 3, s: S { a: 5, b: 6, c: [7, ..] }, b: 5, t: T { s: [98, 108, 97, ..], a: 44 } };
var gs3: S = S { a: 1, b: 2, c: [3, 4] };
var gv: V = V { s: S { a: 3, b: 4, c: [5, 6] }, t: T { s: [104, 97, 104, 97, ..], a: 45 }, a: 46 };
var gv2: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: T { s: [104, 105, 104, 105, ..], a: 47 }, a: 48 };
var gv3: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: T { s: [104, 111, 104, 111, ..], a: 49 }, a: 50 };
var gw: W = W { t: V { s: S { a: 1, b: 2, c: [3, 4] } } };
var gsu: SU = SU { u: UU { a: 5 }, c: 6 };
var guv: UV = UV { anon: AnonAB { a: 6, b: 5 } };
var guv2: UV = UV { anon: AnonAB { b: 7, a: 8 } };
var guv3: UV = UV { anon: AnonAB { b: 8, a: 7 } };
var phdr: pkthdr = pkthdr { daddr: in6_addr { u: In6AddrU { u6_addr8: [6, 5, 4, 3, ..] } }, saddr: in6_addr { u: In6AddrU { u6_addr8: [9, 8, 7, 6, ..] } } };
var global: i32 = 0;
var seaI: i32 = 0;
fn inc_global() -> void { unsafe {
    global += 1;
} }
var global_wrap: [2]Wrap = [ Wrap { func: (&inc_global) as ptr void }, Wrap { func: (&inc_global) as ptr void } ];
fn print_(name: str, var p: ptr const u8, var size: usize) -> void { unsafe {
    var r1: c_int = printf("%s:", name);
    while (size != 0) {
        size -= 1;
        var r2: c_int = printf(" %x", *p);
        p = p + 1;
    }
    var r3: c_int = printf("\n");
} }
fn foo(w: ptr W, phdr_: ptr pkthdr) -> void { unsafe {
    var ls: S = S { a: 1, b: 2, c: [3, 4] };
    var ls2: S = S { a: 1, b: 2, c: [3, 4] };
    var lt: T = T { s: [104, 101, 108, 108, 111, ..], a: 42 };
    var lu: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var lu1: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var lu2: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var pls: ptr const S = (&ls) as ptr const S;
    var ls21: S = *pls;
    var lu22: U = U { a: 3, s: ls21, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var lu21: U = U { a: 3, s: ls, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var lu3: U = U { a: 3, s: S { a: 5, b: 6, c: [7, 8] }, b: 4, t: T { s: [104, 117, 104, 117, ..], a: 43 } };
    var lu4: U = U { a: 3, s: S { a: 5, b: 6, c: [7, ..] }, b: 5, t: T { s: [98, 108, 97, ..], a: 44 } };
    var ls3: S = S { a: 1, b: 2, c: [3, 4] };
    var lv: V = V { s: S { a: 3, b: 4, c: [5, 6] }, t: T { s: [104, 97, 104, 97, ..], a: 45 }, a: 46 };
    var lv2: V = V { s: (*w).t.s, t: T { s: [104, 105, 104, 105, ..], a: 47 }, a: 48 };
    var lv3: V = V { s: S { a: 7, b: 8, c: [9, 10] }, t: (*w).t.t, a: 50 };
    var phdrLocal: ptr const pkthdr = phdr_;
    var flow: flowi6 = flowi6 { daddr: (*phdrLocal).daddr, saddr: (*phdrLocal).saddr };
    var elt: i32 = 0x42;
    var lt2: T = T { s: [0, 9, 9, 9, (elt + 1) as u8, (elt + 1) as u8, (elt + 1) as u8, (elt + 1) as u8, elt as u8, elt as u8, elt as u8, 0, 0, 0, 0, 0], a: 1 };
    print_("ls", (&ls) as ptr const u8, sizeof(S));
    print_("ls2", (&ls2) as ptr const u8, sizeof(S));
    print_("lt", (&lt) as ptr const u8, sizeof(T));
    print_("lu", (&lu) as ptr const u8, sizeof(U));
    print_("lu1", (&lu1) as ptr const u8, sizeof(U));
    print_("lu2", (&lu2) as ptr const u8, sizeof(U));
    print_("ls21", (&ls21) as ptr const u8, sizeof(S));
    print_("lu21", (&lu21) as ptr const u8, sizeof(U));
    print_("lu22", (&lu22) as ptr const u8, sizeof(U));
    print_("lu3", (&lu3) as ptr const u8, sizeof(U));
    print_("lu4", (&lu4) as ptr const u8, sizeof(U));
    print_("ls3", (&ls3) as ptr const u8, sizeof(S));
    print_("lv", (&lv) as ptr const u8, sizeof(V));
    print_("lv2", (&lv2) as ptr const u8, sizeof(V));
    print_("lv3", (&lv3) as ptr const u8, sizeof(V));
    print_("lt2", (&lt2) as ptr const u8, sizeof(T));
    print_("flow", (&flow) as ptr const u8, sizeof(flowi6));
} }
fn test_compound_with_relocs() -> void { unsafe {
    var local_wrap: [2]Wrap = [ Wrap { func: (&inc_global) as ptr void }, Wrap { func: (&inc_global) as ptr void } ];
    var p: ptr (() -> void) = null;
    p = global_wrap[0].func as ptr (() -> void);
    (*p)();
    p = global_wrap[1].func as ptr (() -> void);
    (*p)();
    p = local_wrap[0].func as ptr (() -> void);
    (*p)();
    p = local_wrap[1].func as ptr (() -> void);
    (*p)();
} }
fn sys_ni() -> void { unsafe {
    var r1: c_int = printf("ni\n");
} }
fn sys_one() -> void { unsafe {
    var r2: c_int = printf("one\n");
} }
fn sys_two() -> void { unsafe {
    var r3: c_int = printf("two\n");
} }
fn sys_three() -> void { unsafe {
    var r4: c_int = printf("three\n");
} }
type fptr = (() -> void);
var table: [3]fptr = [sys_one, sys_two, sys_three];
fn test_multi_relocs() -> void { unsafe {
    for (var i: usize = 0; i < 3; i += 1) {
        table[i]();
    }
} }
fn test_correct_filling(x: ptr SEA) -> void { unsafe {
    if ((*x).i != 0 || (*x).j != 5 || (*x).k != 0 || (*x).l != 0) {
        var r5: c_int = printf("sea_fill%d: wrong\n", seaI);
    } else {
        var r6: c_int = printf("sea_fill%d: okay\n", seaI);
    }
    seaI += 1;
} }
fn test_zero_init() -> i32 {
    var b: SEB = SEB { a: SEA { j: 5 } };
    var c: SEC = SEC { a: SEA { j: 5 } };
    var d: SED = SED { a: SEA { j: 5 } };
    test_correct_filling((&b.a) as ptr SEA);
    test_correct_filling((&c.a) as ptr SEA);
    test_correct_filling((&d.a) as ptr SEA);
    return 0;
}
fn main() -> i32 { unsafe {
    print_("ce", (&ce) as ptr const u8, sizeof(contains_empty));
    print_("gs", (&gs) as ptr const u8, sizeof(S));
    print_("gs2", (&gs2) as ptr const u8, sizeof(S));
    print_("gt", (&gt) as ptr const u8, sizeof(T));
    print_("gu", (&gu) as ptr const u8, sizeof(U));
    print_("gu2", (&gu2) as ptr const u8, sizeof(U));
    print_("gu3", (&gu3) as ptr const u8, sizeof(U));
    print_("gu4", (&gu4) as ptr const u8, sizeof(U));
    print_("gs3", (&gs3) as ptr const u8, sizeof(S));
    print_("gv", (&gv) as ptr const u8, sizeof(V));
    print_("gv2", (&gv2) as ptr const u8, sizeof(V));
    print_("gv3", (&gv3) as ptr const u8, sizeof(V));
    print_("sinit16", raw_ptr(sinit16) as ptr const u8, sizeof([2]SS));
    print_("gw", (&gw) as ptr const u8, sizeof(W));
    print_("gsu", (&gsu) as ptr const u8, sizeof(SU));
    print_("guv", (&guv) as ptr const u8, sizeof(UV));
    print_("guv.b", (&guv.anon.b) as ptr const u8, sizeof(u8));
    print_("guv2", (&guv2) as ptr const u8, sizeof(UV));
    print_("guv3", (&guv3) as ptr const u8, sizeof(UV));
    print_("phdr", (&phdr) as ptr const u8, sizeof(pkthdr));
    foo((&gw) as ptr W, (&phdr) as ptr pkthdr);
    test_compound_with_relocs();
    test_multi_relocs();
    test_zero_init();
    return 0;
} }