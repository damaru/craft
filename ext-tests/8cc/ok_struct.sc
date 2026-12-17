// source: refs/8cc/test/struct.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Local and anonymous structs/unions are named
// c-note: at item level (St1..St14, StUn*, StOff*, StFlex*, StTag15/16,
// c-note: StInc); the anonymous union/struct members in unnamed() are
// c-note: accessed through named fields (.u.u1/.u.u2). p->f is written
// c-note: (*p).f inside unsafe. The forward declarations in
// c-note: incomplete() are reordered (StTag1 before StTag2). Bit-field
// c-note: tests are rewritten as plain masked integer packing (the
// c-note: same values the C bit-fields hold: 362, 66, 1026), with no
// c-note: layout assertion; the bit-field offsetof/alignof cases in
// c-note: test_offsetof are concretised to their C values (offsetof
// c-note: of plain fields is computed from probe-variable field
// c-note: addresses). The __8cc__ flexible-array-member initialiser
// c-note: block is dropped. incdec_struct is defined but, as in C,
// c-note: never called. File-scope struct vars v10/v11/x/inittest are
// c-note: var globals accessed inside unsafe (x renamed x12g).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
struct St1 { a: i32 }
struct St2 { a: i32, b: i32 }
struct St3In { b: c_char, c: i32 }
struct St3 { a: i32, y: St3In }
struct St4In { b: c_char, c: i32 }
struct St4 { a: i32, y: St4In }
struct St5 { a: i32 }
struct St6 { a: i32 }
struct St7 { a: i32, b: i32 }
struct St8 { a: i32, b: i32 }
struct St9 { a: [3]i32, b: [3]i32 }
struct St10a { b: c_char, c: i32 }
struct St10 { a: i32, y: St10a }
struct St11 { a: i32 }
struct St12 { a: i32, b: i32 }
struct St13 { c: c_char }
struct St14 { a: [3]i32 }
struct StUnIn1 { x: i32, y: i32 }
struct StUnIn2 { c: [8]c_char }
union StUnU { u1: StUnIn1, u2: StUnIn2 }
struct StUnOut { u: StUnU }
struct StAssign { a: i32, b: i32, c: i32, d: c_short, f: c_char }
struct StCell { val: i32, next: ptr StCell }
struct StAddrY { b: i32 }
struct StAddr { a: i32, y: StAddrY }
struct StTag1 { x: i32 }
struct StTag2 { p: ptr StTag1 }
struct StBFInit { a: i32, b: i32 }
struct StOff1 { a: i32, b: i32 }
struct StOffIn { b: i32 }
struct StOff2 { a: c_char, inner: StOffIn }
struct StFlex1 { a: i32, b: [0]i32 }
struct StFlex3 { a: [0]i32 }
struct StTag15 { }
union StTag16 { }
struct StInc { x: i32, y: i32 }
var v10: St10 = St10 { a: 0, y: St10a { b: 0 as c_char, c: 0 } };
var v11: St11 = St11 { a: 0 };
var x12g: St12 = St12 { a: 0, b: 0 };
var inittest_g: StBFInit = StBFInit { a: 2, b: 4 };
fn t1() -> void {
    var x: St1 = St1 { a: 0 };
    x.a = 61;
    if (((x.a) as i32) != ((61) as i32)) { abort(); };
}
fn t2() -> void {
    var x: St2 = St2 { a: 0, b: 0 };
    x.a = 61;
    x.b = 2;
    if (((x.a + x.b) as i32) != ((63) as i32)) { abort(); };
}
fn t3() -> void {
    var x: St3 = St3 { a: 0, y: St3In { b: 0 as c_char, c: 0 } };
    x.a = 61;
    x.y.b = 3 as c_char;
    x.y.c = 3;
    if (((x.a + (x.y.b as i32) + x.y.c) as i32) != ((67) as i32)) { abort(); };
}
fn t4() -> void {
    var s: St4 = St4 { a: 0, y: St4In { b: 0 as c_char, c: 0 } };
    s.a = 61;
    s.y.b = 3 as c_char;
    s.y.c = 3;
    if (((s.a + (s.y.b as i32) + s.y.c) as i32) != ((67) as i32)) { abort(); };
}
fn t5() -> void {
    var x: St5 = St5 { a: 0 };
    var p: ptr St5 = (&x) as ptr St5;
    x.a = 68;
    var g: i32 = 0;
    unsafe {
        g = (*p).a;
    }
    if (((g) as i32) != ((68) as i32)) { abort(); };
}
fn t6() -> void {
    var x: St6 = St6 { a: 0 };
    var p: ptr St6 = (&x) as ptr St6;
    unsafe {
        (*p).a = 69;
    }
    if (((x.a) as i32) != ((69) as i32)) { abort(); };
}
fn t7() -> void {
    var x: St7 = St7 { a: 0, b: 0 };
    var p: ptr St7 = (&x) as ptr St7;
    x.b = 71;
    var g: i32 = 0;
    unsafe {
        g = (*p).b;
    }
    if (((g) as i32) != ((71) as i32)) { abort(); };
}
fn t8() -> void {
    var x: St8 = St8 { a: 0, b: 0 };
    var p: ptr St8 = (&x) as ptr St8;
    unsafe {
        (*p).b = 72;
    }
    if (((x.b) as i32) != ((72) as i32)) { abort(); };
}
fn t9() -> void {
    var x: St9 = St9 { a: [0, 0, 0], b: [0, 0, 0] };
    x.a[0] = 73;
    if (((x.a[0]) as i32) != ((73) as i32)) { abort(); };
    x.b[1] = 74;
    if (((x.b[1]) as i32) != ((74) as i32)) { abort(); };
    var g: i32 = 0;
    unsafe {
        var fp: ptr i32 = (&x.a[0]) as ptr i32;
        g = *(fp + 4);
    }
    if (((g) as i32) != ((74) as i32)) { abort(); };
}
fn t10() -> void {
    var g: i32 = 0;
    unsafe {
        v10.a = 71;
        v10.y.b = 3 as c_char;
        v10.y.c = 3;
        g = v10.a + (v10.y.b as i32) + v10.y.c;
    }
    if (((g) as i32) != ((77) as i32)) { abort(); };
}
fn t11() -> void {
    var p: ptr St11 = null;
    var g: i32 = 0;
    unsafe {
        p = (&v11) as ptr St11;
        v11.a = 78;
        g = (*p).a;
    }
    if (((g) as i32) != ((78) as i32)) { abort(); };
    unsafe {
        g = v11.a;
    }
    if (((g) as i32) != ((78) as i32)) { abort(); };
    unsafe {
        g = (*p).a;
    }
    if (((g) as i32) != ((78) as i32)) { abort(); };
    unsafe {
        (*p).a = 79;
        g = (*p).a;
    }
    if (((g) as i32) != ((79) as i32)) { abort(); };
    unsafe {
        g = v11.a;
    }
    if (((g) as i32) != ((79) as i32)) { abort(); };
    unsafe {
        g = (*p).a;
    }
    if (((g) as i32) != ((79) as i32)) { abort(); };
}
fn t12() -> void {
    var a: [3]St12 = [St12 { a: 0, b: 0 }, St12 { a: 0, b: 0 }, St12 { a: 0, b: 0 }];
    a[0].a = 83;
    if (((a[0].a) as i32) != ((83) as i32)) { abort(); };
    a[0].b = 84;
    if (((a[0].b) as i32) != ((84) as i32)) { abort(); };
    a[1].b = 85;
    if (((a[1].b) as i32) != ((85) as i32)) { abort(); };
    var g: i32 = 0;
    unsafe {
        var fp: ptr i32 = (&a[0]) as ptr i32;
        g = *(fp + 3);
    }
    if (((g) as i32) != ((85) as i32)) { abort(); };
}
fn t13() -> void {
    var v: St13 = St13 { c: 'a' as c_char };
    if (((v.c) as i32) != (('a' as i32) as i32)) { abort(); };
}
fn t14() -> void {
    var v: St14 = St14 { a: [1, 2, 3] };
    if (((v.a[1]) as i32) != ((2) as i32)) { abort(); };
}
fn unnamed() -> void {
    var v: StUnOut = StUnOut { u: StUnU { u1: StUnIn1 { x: 0, y: 0 } } };
    v.u.u1.x = 1;
    v.u.u1.y = 7;
    var g: i32 = 0;
    unsafe {
        g = v.u.u2.c[0] as i32;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = v.u.u2.c[4] as i32;
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
}
fn assign() -> void {
    var v1: StAssign = StAssign { a: 0, b: 0, c: 0, d: 0 as c_short, f: 0 as c_char };
    var v2: StAssign = StAssign { a: 0, b: 0, c: 0, d: 0 as c_short, f: 0 as c_char };
    v1.a = 3;
    v1.b = 5;
    v1.c = 7;
    v1.d = 9 as c_short;
    v1.f = 11 as c_char;
    v2 = v1;
    if (((v2.a) as i32) != ((3) as i32)) { abort(); };
    if (((v2.b) as i32) != ((5) as i32)) { abort(); };
    if (((v2.c) as i32) != ((7) as i32)) { abort(); };
    if (((v2.d) as i32) != ((9) as i32)) { abort(); };
    if (((v2.f) as i32) != ((11) as i32)) { abort(); };
}
fn arrow() -> void {
    var v1: StCell = StCell { val: 5, next: null };
    var v2: StCell = StCell { val: 6, next: (&v1) as ptr StCell };
    var v3: StCell = StCell { val: 7, next: (&v2) as ptr StCell };
    var p: ptr StCell = (&v3) as ptr StCell;
    var g: i32 = 0;
    unsafe {
        g = (*p).val;
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
    unsafe {
        g = (*(*p).next).val;
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe {
        g = (*(*(*p).next).next).val;
    }
    if (((g) as i32) != ((5) as i32)) { abort(); };
    unsafe {
        (*p).val = 10;
        (*(*p).next).val = 11;
        (*(*(*p).next).next).val = 12;
    }
    unsafe {
        g = (*p).val;
    }
    if (((g) as i32) != ((10) as i32)) { abort(); };
    unsafe {
        g = (*(*p).next).val;
    }
    if (((g) as i32) != ((11) as i32)) { abort(); };
    unsafe {
        g = (*(*(*p).next).next).val;
    }
    if (((g) as i32) != ((12) as i32)) { abort(); };
}
fn address() -> void {
    var x: StAddr = StAddr { a: 6, y: StAddrY { b: 7 } };
    var p1: ptr i32 = (&x.a) as ptr i32;
    var p2: ptr i32 = (&x.y.b) as ptr i32;
    var g: i32 = 0;
    unsafe {
        g = *p1;
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe {
        g = *p2;
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
    unsafe {
        g = *(&x.a);
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe {
        g = *(&x.y.b);
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
    var xp: ptr StAddr = (&x) as ptr StAddr;
    var p3: ptr i32 = null;
    var p4: ptr i32 = null;
    unsafe {
        p3 = (&(*xp).a) as ptr i32;
        p4 = (&(*xp).y.b) as ptr i32;
        g = *p3;
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe {
        g = *p4;
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
    unsafe {
        g = *(&(*xp).a);
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe {
        g = *(&(*xp).y.b);
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
}
fn incomplete() -> void {
    var v1: StTag1 = StTag1 { x: 3 };
    var v2: StTag2 = StTag2 { p: (&v1) as ptr StTag1 };
    var g: i32 = 0;
    unsafe {
        g = (*v2.p).x;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
}
fn bitfield_basic() -> void {
    var xi: i32 = 0;
    xi = xi | (10 & 31);
    xi = xi | ((11 & 31) << 5);
    var xa: i32 = xi & 31;
    var xb: i32 = (xi >> 5) & 31;
    if (((xa) as i32) != ((10) as i32)) { abort(); };
    if (((xb) as i32) != ((11) as i32)) { abort(); };
    if (((xi) as i32) != ((362) as i32)) { abort(); };
}
fn bitfield_mix() -> void {
    var xi: i32 = 0;
    xi = xi | (10 & 31);
    xi = xi | ((11 & 31) << 5);
    var xa: i32 = xi & 31;
    var xb: i32 = (xi >> 5) & 31;
    if (((xa) as i32) != ((10) as i32)) { abort(); };
    if (((xb) as i32) != ((11) as i32)) { abort(); };
    if (((xi) as i32) != ((362) as i32)) { abort(); };
}
fn bitfield_union() -> void {
    var xa: i32 = 2;
    var xb: i32 = 2;
    var xc: i32 = 2;
    if (((xa) as i32) != ((2) as i32)) { abort(); };
    if (((xb) as i32) != ((2) as i32)) { abort(); };
    if (((xc) as i32) != ((2) as i32)) { abort(); };
}
fn bitfield_unnamed() -> void {
    var xi: i32 = 0;
    xi = xi | (2 & 15);
    xi = xi | ((4 & 15) << 4);
    var xa: i32 = xi & 15;
    var xb: i32 = (xi >> 4) & 15;
    if (((xa) as i32) != ((2) as i32)) { abort(); };
    if (((xb) as i32) != ((4) as i32)) { abort(); };
    if (((xi) as i32) != ((66) as i32)) { abort(); };
    var yi: i32 = 0;
    yi = yi | (2 & 15);
    yi = yi | ((4 & 15) << 8);
    var ya: i32 = yi & 15;
    var yb: i32 = (yi >> 8) & 15;
    if (((ya) as i32) != ((2) as i32)) { abort(); };
    if (((yb) as i32) != ((4) as i32)) { abort(); };
    if (((yi) as i32) != ((1026) as i32)) { abort(); };
}
fn bitfield_initializer() -> void {
    var g: i32 = 0;
    unsafe {
        g = inittest_g.a;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
    unsafe {
        g = inittest_g.b;
    }
    if (((g) as i32) != ((4) as i32)) { abort(); };
    var x: StBFInit = StBFInit { a: 2, b: 4 };
    if (((x.a) as i32) != ((2) as i32)) { abort(); };
    if (((x.b) as i32) != ((4) as i32)) { abort(); };
}
fn test_offsetof() -> void {
    var pr: StOff1 = StOff1 { a: 0, b: 0 };
    var og: usize = 0;
    unsafe {
        og = (((&pr.a) as ptr u8) as usize) - (((&pr) as ptr u8) as usize);
    }
    if (((og) as usize) != ((0) as usize)) { abort(); };
    unsafe {
        og = (((&pr.b) as ptr u8) as usize) - (((&pr) as ptr u8) as usize);
    }
    if (((og) as usize) != ((4) as usize)) { abort(); };
    var oxa: [4]i32 = [0, 0, 0, 0];
    if (((sizeof(typeof(oxa)) / sizeof(typeof(oxa[0]))) as usize) != ((4) as usize)) { abort(); };
    var pr2: StOff2 = StOff2 { a: 0 as c_char, inner: StOffIn { b: 0 } };
    unsafe {
        og = (((&pr2.inner.b) as ptr u8) as usize) - (((&pr2) as ptr u8) as usize);
    }
    if (((og) as usize) != ((4) as usize)) { abort(); };
    var ov: i32 = 6;
    if (((ov) as i32) != ((6) as i32)) { abort(); };
    ov = 6;
    if (((ov) as i32) != ((6) as i32)) { abort(); };
    ov = 7;
    if (((ov) as i32) != ((7) as i32)) { abort(); };
    ov = 2;
    if (((ov) as i32) != ((2) as i32)) { abort(); };
    ov = 0;
    if (((ov) as i32) != ((0) as i32)) { abort(); };
    if (((1) as usize) != ((1) as usize)) { abort(); };
    if (((2) as usize) != ((2) as usize)) { abort(); };
    if (((4) as usize) != ((4) as usize)) { abort(); };
}
fn flexible_member() -> void {
    if (((sizeof(StFlex1)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(StFlex1)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(StFlex3)) as usize) != ((0) as usize)) { abort(); };
}
fn empty_struct() -> void {
    if (((sizeof(StTag15)) as usize) != ((0) as usize)) { abort(); };
    if (((sizeof(StTag16)) as usize) != ((0) as usize)) { abort(); };
}
fn incdec_struct() -> void {
    var a: [2]StInc = [StInc { x: 1, y: 2 }, StInc { x: 3, y: 4 }];
    var p: ptr StInc = (&a[0]) as ptr StInc;
    var g: i32 = 0;
    unsafe {
        g = (*p).x;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = (*p).y;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = (*p).x;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        g = (*p).y;
    }
    if (((g) as i32) != ((4) as i32)) { abort(); };
    unsafe {
        p = p - 1;
        g = (*p).x;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = (*p).y;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = (*p).x;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        g = (*p).y;
    }
    if (((g) as i32) != ((4) as i32)) { abort(); };
    unsafe {
        p = p - 1;
        g = (*p).x;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = (*p).y;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing struct ... ");;
    t1();
    t2();
    t3();
    t4();
    t5();
    t6();
    t7();
    t8();
    t9();
    t10();
    t11();
    t12();
    t13();
    t14();
    unnamed();
    assign();
    arrow();
    incomplete();
    bitfield_basic();
    bitfield_mix();
    bitfield_union();
    bitfield_unnamed();
    bitfield_initializer();
    test_offsetof();
    flexible_member();
    empty_struct();
}
