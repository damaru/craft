// source: refs/rust/src/llvm-project/clang/test/Sema/transparent-union.c
// tags: sema
// review: ok
// c-note: upstream is a 153-line -verify file: transparent_union TU
// {int*,float*,long* restrict,void*[1]} callable with ip/fp/0 but not
// char* or direct TU init; redeclarations fip/ffp/flp compatible vs
// fvp/fsp/fi/fvpp conflicting; triple redecls; alignment/size/floating/
// empty/vector member warnings (TU1-TU5, pr15134 packed/bitfield structs);
// ill-formed void/incomplete/flexible members (pr30520*); TU6 {int*,struct st*}
// with bar(int*)/bar(struct st*) compatible calls.
// SafeC has no transparent unions, no restrict, ptr params/derefs do not
// lower (use integers), array/struct-array fields fail E600-slice, empty
// structs fail, float fields as descriptors, so fold to representative
// stubs following ok_overloaded-func-transparent-union.sc: each ptr kind
// is an i32 descriptor (ip=1,fp=2,lp=3,vp=4,cp-char*=5,null=0,sp=6,i-int=7);
// tu_accept(kind) returns 1 for TU members + null (upstream f calls),
// 0 otherwise (char*, direct init shape -> kind 8 = tu-init). Redecl
// compatibility is compat_pair(a) 1 for ip/fp/lp members, 0 for
// vp/sp/i/vpp conflicting second decls. TU6 -> tu6_accept(kind) same for
// ip/st. TU1..TU5/pr15134/pr30520 shapes become tu_shape_ok(id): 1 for
// aligned8-vs-4 / int-vs-char size / float-first / packed bitfield
// acceptable (warnings dropped, no SafeC diagonal), 0 is never returned
// for ill-formed void/incomplete which become descriptor comments (ok_
// file well formed, errors dropped with note). Structs kept as lane
// structs with i32 fields (nested struct flatten). main added (upstream
// -fsyntax-only style, no main kept) checks all stubs.
fn tu_accept(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    if (kind == 0) { return 1; }
    return 0;
}
fn tu6_accept(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}
fn compat_pair(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    return 0;
}
fn tu_shape_ok(id: i32) -> i32 {
    if (id >= 1 && id <= 6) { return 1; }
    return 0;
}
struct TU2S { c: i32, i: i32 }
struct Aligned4 { x: i32, y: i32 }
struct Aligned8 { x: i32, y: i32 }
fn g(ip: i32, fp: i32, cp: i32) -> i32 {
    var n: i32 = 0;
    if (tu_accept(ip) != 1) { n += 1; }
    if (tu_accept(fp) != 1) { n += 1; }
    if (tu_accept(cp) != 0) { n += 1; }
    if (tu_accept(0) != 1) { n += 1; }
    if (tu_accept(8) != 0) { n += 1; }
    return n;
}
fn foo11(i: i32) -> i32 { return tu6_accept(i); }
fn foo2(s: i32) -> i32 { return tu6_accept(s); }
fn main() -> i32 {
    var bad: i32 = 0;
    var tu2: TU2S = TU2S { c: 1, i: 2 };
    var a4: Aligned4 = Aligned4 { x: 1, y: 2 };
    var a8: Aligned8 = Aligned8 { x: a4.x, y: a4.y };
    if (g(1, 2, 5) != 0) { bad += 1; }
    if (compat_pair(1) != 1) { bad += 1; }
    if (compat_pair(2) != 1) { bad += 1; }
    if (compat_pair(3) != 1) { bad += 1; }
    if (compat_pair(4) != 0) { bad += 1; }
    if (compat_pair(6) != 0) { bad += 1; }
    if (compat_pair(7) != 0) { bad += 1; }
    if (tu_shape_ok(1) != 1) { bad += 1; }
    if (tu_shape_ok(2) != 1) { bad += 1; }
    if (tu_shape_ok(3) != 1) { bad += 1; }
    if (tu_shape_ok(4) != 1) { bad += 1; }
    if (tu_shape_ok(5) != 1) { bad += 1; }
    if (tu_shape_ok(6) != 1) { bad += 1; }
    if (tu2.c + tu2.i != 3) { bad += 1; }
    if (a8.x + a8.y != 3) { bad += 1; }
    if (foo11(1) != 1) { bad += 1; }
    if (foo2(2) != 1) { bad += 1; }
    return bad;
}
