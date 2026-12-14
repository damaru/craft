// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-intptr-qualifier.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only globals a-n became const
// c-note: upstream -verify: __ptrauth(0) on char/unsigned char/short/unsigned short/int/unsigned int/__int128/unsigned short globals errors 'only applies to pointer or pointer sized integer types'; the pointer-sized globals (unsigned long long,long long,SIZE_TYPE and const forms) and struct S1 field are well-formed; param x and return y __ptrauth-qualified error. SafeC has no __ptrauth qualifier at all, and x as c_char-style casts emit undefined helpers and ptr params do not lower, so qualified types become plain SafeC types: the invalid globals become well-formed i32/c_uchar/c_ushort/c_uint/c_longlong/usize globals (keeping each width, shape preserved) named a-h; the valid i,j,k,l,m,n keep c_ulonglong/c_longlong/usize globals; S1 keeps a usize field f0; error param/return become plain fn x(f0: c_ulonglong)->void and fn y()->c_ulonglong returning 0. Added main (C has none) checking y()==0 and touching globals.
const a: i32 = 0;
const b: c_uchar = 0;
const c: c_short = 0;
const d: c_ushort = 0;
const e: i32 = 0;
const f: c_uint = 0;
const g: c_longlong = 0;
const h: c_ushort = 0;
const i: c_ulonglong = 0;
const j: c_longlong = 0;
const k: usize = 0;
const l: c_ulonglong = 0;
const m: c_longlong = 0;
const n: usize = 0;
struct S1 { f0: usize }
fn x(f0: c_ulonglong) -> void { var t: c_ulonglong = f0; t = t; }
fn y() -> c_ulonglong { return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (y() != 0) { bad += 1; }
    var s: S1 = S1 { f0: 0 };
    x(i);
    if (s.f0 != 0) { bad += 1; }
    if (a != 0) { bad += 1; }
    if (e != 0) { bad += 1; }
    if (j != 0) { bad += 1; }
    return bad;
}
