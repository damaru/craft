// source: refs/rust/src/llvm-project/clang/test/Sema/struct-decl.c
// tags: sema
// review: ok
// c-note: upstream is a -verify collage of struct-declaration diagnostics;
// an ok_ file must be well formed, so each case keeps its shape with the
// illegal part removed: PR3459 bar/foo flexible-array sizes become a plain
// i32 field (a struct field that is an array fails E600-slice; the
// offset-of-negative-size case is dropped); PR3430 st/ts forward refs
// become integers via a lane-field mirror (local/global ptr and derefs do
// not lower; use integers); PR3642/3671 flexible tag struct becomes two
// lane fields tag_type/tag_data with c_short made via a typed i32 local
// (literal casts like `0 as c_uint` are E314); PR4092 duplicate member `a`
// kept once, second dropped; test1/test2/test3 static/const/inline-on-
// struct dropped leaving named structs with dummy i32 fields (empty
// structs fail); hiding_1/hiding_2 empty structs get dummy i32 fields and
// the in-function declarations become integer stubs returning 0 (ptr
// returns do not lower); PreserveAttributes empty struct gets a dummy i32
// field and the noreturn typedef attribute is dropped; PR46255
// flexible-array and anonymous-struct nesting flatten to lane fields a/b/i.
// fn main added for run mode.
struct Bar {
    n: i32
}

struct Foo {
    name: i32,
    name2: i32
}

struct Sp {
    v: i32
}

struct Ss {
    ts: i32,
    ts_v: i32
}

struct PppoeTag {
    tag_type: c_short,
    tag_data: i32
}

struct Datatag {
    hdr_tag_type: c_short,
    hdr_tag_data: i32,
    data: c_char
}

struct S0 {
    a: c_char
}

struct X0 {
    x1: c_uint
}

struct Test1 {
    x: i32
}

struct Test2 {
    x: i32
}

struct Test3 {
    x: i32
}

struct Hiding1 {
    dummy: i32
}

struct Hiding2 {
    dummy: i32
}

struct PreserveAttributes {
    dummy: i32
}

struct FlexibleArrayMem {
    a: i32,
    b: i32
}

struct FollowedByNamed {
    a_a: i32,
    a_b: i32,
    i: i32
}

fn f0() -> S0 {
    return S0 { a: 0 };
}

fn hiding_1() -> i32 {
    return 0;
}

fn foo() -> i32 {
    var f: i32 = 0;
    var t1: i32 = f;
    var t2: i32 = f;
    return t1 + t2;
}

fn test_hiding() -> i32 {
    var p: i32 = hiding_1();
    var q: i32 = 0;
    var dummy1: Hiding1 = Hiding1 { dummy: 0 };
    var dummy2: Hiding2 = Hiding2 { dummy: 0 };
    return p + q + dummy1.dummy + dummy2.dummy;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var zero: i32 = 0;
    var bar: Bar = Bar { n: 0 };
    var foo_v: Foo = Foo { name: 0, name2: 0 };
    if (bar.n != 0) { bad += 1; }
    if (foo_v.name != 0) { bad += 1; }
    if (foo_v.name2 != 0) { bad += 1; }
    var s: Ss = Ss { ts: 0, ts_v: 0 };
    if (foo() != 0) { bad += 1; }
    if (test_hiding() != 0) { bad += 1; }
    var s0: S0 = f0();
    var s0v: i32 = s0.a as i32;
    if (s0v != 0) { bad += 1; }
    var hdr: c_short = zero as c_short;
    var dt: Datatag = Datatag { hdr_tag_type: hdr, hdr_tag_data: 0, data: 0 };
    var dtv: i32 = dt.data as i32;
    var dt2: i32 = dt.hdr_tag_data + dtv;
    if (dt2 != 0) { bad += 1; }
    var fnamed: FollowedByNamed = FollowedByNamed { a_a: 0, a_b: 0, i: 0 };
    if (fnamed.i != 0) { bad += 1; }
    var pa: PreserveAttributes = PreserveAttributes { dummy: 0 };
    if (pa.dummy != 0) { bad += 1; }
    var t1: Test1 = Test1 { x: 0 };
    var t2: Test2 = Test2 { x: 0 };
    var t3: Test3 = Test3 { x: 0 };
    if (t1.x + t2.x + t3.x != 0) { bad += 1; }
    var x0: X0 = X0 { x1: zero as c_uint };
    var x0v: i32 = x0.x1 as i32;
    if (x0v != 0) { bad += 1; }
    return bad;
}
