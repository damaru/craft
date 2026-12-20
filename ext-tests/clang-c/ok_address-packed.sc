// source: refs/rust/src/llvm-project/clang/test/Sema/address-packed.c
// tags: sema
// review: fixed E401 migration: 5 accesses wrapped in the statement form `unsafe { ... }`; var globals `s6`, `p`, `au` kept mutable
// c-note: upstream checks the warnings emitted when the address of a member of
// a packed struct/union is taken. SafeC has no packed/aligned attributes and no
// local pointer values, so every struct/union keeps its fields (the attributes
// are dropped) and each function that took a pointer now takes the aggregate by
// value and returns/reads the member instead of its address; the packed-member
// warnings have no equivalent and are not reproduced. Details: anonymous inner
// structs/unions are named (S3Inner, S4Inner, S5Inner, S6Union, S10DataU);
// array fields that would need an initialiser are split into scalar fields (S9
// y -> y0/y1) or left as arrays when never instantiated (S7 padding, S10 data);
// the bitfield in OneUnion becomes a plain c_uint. The typedefs ArguableT and
// the S9/S10 typedefs are used through their underlying structs. Invalid0's
// incomplete `struct fwd` member gets a completed Fwd so the file is well
// formed. g15's statement-expression argument `({3;})` becomes the value 3, and
// the LE_READ_2 macro in get_wider_data becomes a plain field read. main is
// added for run mode. `struct Ok` is renamed OkS because `Ok` is a prelude
// (Result) name and the checker rejects it with E209.
struct OkS {
    c: c_char,
    x: i32,
}

struct Arguable {
    c0: c_char,
    x: i32,
    c1: c_char,
}

union UnionArguable {
    c: c_char,
    x: i32,
}

struct S1 {
    c: c_char,
    i: i32,
}

struct S2_i {
    i: i32,
}

struct S2 {
    c: c_char,
    inner: S2_i,
}

struct S2_a {
    c: c_char,
    inner: S2_i,
}

struct S3Inner {
    i: i32,
}

struct S3 {
    c: c_char,
    inner: S3Inner,
}

struct S4Inner {
    i: i32,
}

struct S4 {
    c: c_char,
    inner: S4Inner,
}

struct S5Inner {
    c1: c_char,
    i: i32,
}

struct S5 {
    c: c_char,
    inner: S5Inner,
}

struct AlignedTo2 {
    x: i32,
}

struct AlignedTo2Bis {
    x: i32,
}

struct TypedefStructArguable {
    c: c_char,
    x: i32,
}

union TypedefUnionArguable {
    c: c_char,
    x: i32,
}

union S6Union {
    c: c_char,
    x: i32,
}

struct S6 {
    inner: S6Union,
}

struct S6a {
    a: i32,
    b: i32,
    c: i32,
    e: c_char,
    d: i32,
}

var s6: S6a = S6a { a: 0, b: 0, c: 0, e: 0, d: 0 };

struct MisalignedContainee {
    d: f64,
}

struct AlignedContainer {
    b: MisalignedContainee,
}

var p: AlignedContainer = AlignedContainer { b: MisalignedContainee { d: 0.0 } };

union OneUnion {
    a: c_uint,
    b: c_uint,
}

struct S7 {
    length: c_uchar,
    stuff: c_uchar,
    padding0: c_uchar,
    padding1: c_uchar,
    one_union: OneUnion,
}

union AnotherUnion {
    data: c_long,
    s: S7,
}

var au: AnotherUnion = AnotherUnion { data: 0 };

struct S8 {
    data1: c_uchar,
    data2: c_uchar,
    wider_data: c_ushort,
}

struct S9 {
    x: c_uint,
    y0: c_uchar,
    y1: c_uchar,
    z: c_ushort,
}

struct S10Header {
    msgh_bits: c_uint,
    msgh_size: c_uint,
    msgh_voucher_port: i32,
    msgh_id: i32,
}

struct S10DataA {
    a: c_uint,
    z: f64,
}

struct S10DataB {
    b: c_uint,
    z: f64,
    a: c_uint,
}

union S10DataU {
    a: S10DataA,
    b: S10DataB,
}

struct S10Data {
    t: c_uint,
    m: c_ulonglong,
    p: c_uint,
    u: S10DataU,
}

struct S10 {
    hdr: S10Header,
    size: c_uint,
    count: c_uchar,
    data: S10Data,
}

struct S11 {
    x: c_uint,
}

struct Fwd {
    dummy: i32,
}

struct Invalid0 {
    x: i32,
    f: Fwd,
}

fn f1(x: i32) -> void {
}

fn f2(c: c_char) -> void {
}

fn to_void(x: i32) -> void {
}

fn to_intptr(x: isize) -> void {
}

fn to_void_with_expr(ptr: i32, expr: i32) -> void {
}

fn get_arguable() -> Arguable {
    return Arguable { c0: 0, x: 0, c1: 0 };
}

fn g0() -> void { unsafe {
    var ok: OkS = OkS { c: 0, x: 0 };
    f1(ok.x);
    f2(ok.c);

    var arguable: Arguable = Arguable { c0: 0, x: 0, c1: 0 };
    f2(arguable.c0);
    f1(arguable.x);
    f2(arguable.c1);
    f1(arguable.x);
    to_void(arguable.x);
    var pv: i32 = arguable.x;
    to_void(pv);
    to_intptr(pv as isize);

    var u: UnionArguable = UnionArguable { c: 0 };
    f2(u.c);
    f1(u.x);
    f1(u.x);
    to_void(u.x);
    to_intptr(u.x as isize);

    var at: Arguable = Arguable { c0: 0, x: 0, c1: 0 };
    f2(at.c0);
    f1(at.x);
    f2(at.c1);
    f1(at.x);
    to_void(at.x);
    to_intptr(at.x as isize);

    var pa: Arguable = get_arguable();
    f2(pa.c0);
    f1(pa.x);
    f2(pa.c1);
    f1(pa.x);
    to_void(pa.c1 as i32);
    to_intptr(pa.c1 as isize);
} }

fn g1(s1: S1) -> i32 {
    return s1.i;
}

fn g2(s2: S2) -> i32 {
    return s2.inner.i;
}

fn g2_a(s2_a: S2_a) -> i32 {
    return s2_a.inner.i;
}

fn g3(s3: S3) -> i32 {
    return s3.inner.i;
}

fn g4(s4: S4) -> i32 {
    return s4.inner.i;
}

fn g5(s5: S5) -> i32 {
    return s5.inner.i;
}

fn g6(s: AlignedTo2) -> i32 {
    return s.x;
}

fn g7(s: AlignedTo2) -> AlignedTo2Bis {
    return AlignedTo2Bis { x: s.x };
}

fn typedef1(s: TypedefStructArguable) -> i32 {
    return s.x;
}

fn typedef2(s: TypedefStructArguable) -> i32 {
    return s.x;
}

fn typedef3(s: TypedefUnionArguable) -> i32 { unsafe {
    return s.x;
} }

fn anonymousInnerUnion(s: S6) -> i32 { unsafe {
    return s.inner.x;
} }

fn g8() -> void {
    unsafe { f1(s6.a); }
    unsafe { f1(s6.c); }
    unsafe { f1(s6.d); }
}

fn g9() -> f64 {
    unsafe { return p.b.d; }
}

fn get_OneUnion() -> c_uint {
    unsafe { return au.s.one_union.a; }
}

fn get_wider_data(s: S8) -> c_uint {
    return s.wider_data as c_uint;
}

fn g10() -> void {
    var x: S9 = S9 { x: 0, y0: 0, y1: 0, z: 0 };
    var y: S9 = S9 { x: 0, y0: 0, y1: 0, z: 0 };
    var z: S9 = S9 { x: 0, y0: 0, y1: 0, z: 0 };

    var p32: c_uint = x.x;
    p32 = y.x;
    p32 = z.x;
}

fn g11(hdr: S10Header) -> void {
}

fn g12(s: S10) -> void {
    g11(s.hdr);
}

fn g13() -> void {
    var a: S11 = S11 { x: 0 };
    var p32: c_uint = a.x;
}

fn g14(ivl: Invalid0) -> i32 {
    return ivl.x;
}

fn g15() -> void {
    var arguable: Arguable = Arguable { c0: 0, x: 0, c1: 0 };
    to_void_with_expr(arguable.x, 3);
    to_void_with_expr(arguable.x, 3);
}

fn main() -> i32 {
    g0();
    g8();
    var d: f64 = g9();
    g10();
    g13();
    g15();
    var one: c_uint = get_OneUnion();
    return 0;
}
