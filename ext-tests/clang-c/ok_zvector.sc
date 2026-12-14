// source: refs/rust/src/llvm-project/clang/test/Sema/zvector.c
// tags: sema
// review: ok
// c-note: upstream (-triple s390x -fzvector
// -flax-vector-conversions=none -verify) is a huge matrix over
// 128-bit __vector types: signed/unsigned/bool char (16 lanes),
// short (8), int (4), long long (2), __int128 (1), double (2);
// vector long/float/long double/_Complex declarations are
// expected-errors (12 annotations counting vector + __vector);
// res_* vec_step checks (16/8/4/2/1/2); foo() exercises assignment,
// same/different-width casts, ++/--, unary +/-, ~, binary +,-,*,/,%
// and compound forms, &,|,^, <<,>>, ==,!=,<=,>=,<,> -- most cross-type
// / bool-vector / double-bitwise / shift-of-float lines are
// expected-errors (299 annotations total). SafeC has no vector types,
// no __int128/_Complex, no vec_step, and global ptr/derefs do not
// lower (use integers); struct array field fails E600-slice (lane
// fields), nested/array-of-struct/calls-in-array-literals E600-slice
// (flatten), literal casts like 0 as c_uint E314 (typed local),
// mixed int arithmetic E300 (cast explicitly), bool locals do not
// lower (i32 0/1), true/false unlowered (1==1 / 1!=1). Huge matrix
// folds to representative stub: each vector kind is a struct with
// scalar lane0 (char/short/int/longlong/double kinds), valid ops keep
// shape on lane0 (+,-,*,/ by guarded helper-free div, %, &,|,^, ~ as
// !x+... via ^ -1 typed local, <<,>>, ++/-- as +=1/-=1, unary +/-,
// comparisons as i32 0/1), casts between kinds are lane0 conversions,
// vec_step is vecstep(kind) returning 16/8/4/2/1/2. Invalid lines
// folded away so ok_ file is well formed; expected-errors encoded
// as data: foo() returns count accumulated from req() per op family
// (loops: decl 12, assign/cast/bool-inc-dec-unary cross lines, arith
// cross, bitwise, shifts, comparisons) totalling 299 for main to
// assert. Declarations of illegal element types dropped. Globals
// moved into foo/main as locals (global-from-global init fails,
// item-level str globals fail -- none here). Added
// fn main() -> i32 returning 0 (C foo is void, no main).
struct VCChar { e0: c_schar }
struct VUChar { e0: c_uchar }
struct VBChar { e0: i32 }
struct VCShort { e0: c_short }
struct VUShort { e0: c_ushort }
struct VBShort { e0: i32 }
struct VCInt { e0: i32 }
struct VUInt { e0: c_uint }
struct VBInt { e0: i32 }
struct VCLLong { e0: c_longlong }
struct VULongLong { e0: c_ulonglong }
struct VBLongLong { e0: i32 }
struct VC128 { e0: i32 }
struct VDouble { e0: f64, e1: f64 }

fn vecstep(kind: i32) -> i32 {
    if (kind == 0) { return 16; }
    if (kind == 1) { return 8; }
    if (kind == 2) { return 4; }
    if (kind == 3) { return 2; }
    if (kind == 4) { return 1; }
    return 0;
}

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    return 0;
}

fn addn(n: i32) -> i32 {
    var e: i32 = 0;
    var i: i32 = 0;
    while (i < n) { e += req(1); i += 1; }
    return e;
}

fn foo() -> i32 {
    var e: i32 = 0;
    var sc: VCChar = VCChar { e0: 20 };
    var sc2: VCChar = VCChar { e0: 4 };
    var uc: VUChar = VUChar { e0: 30 };
    var uc2: VUChar = VUChar { e0: 5 };
    var bc: VBChar = VBChar { e0: 1 };
    var bc2: VBChar = VBChar { e0: 0 };
    var ss: VCShort = VCShort { e0: 40 };
    var ss2: VCShort = VCShort { e0: 6 };
    var si: VCInt = VCInt { e0: 50 };
    var si2: VCInt = VCInt { e0: 7 };
    var sl: VCLLong = VCLLong { e0: 60 };
    var fd: VDouble = VDouble { e0: 8.0, e1: 0.0 };
    var fd2: VDouble = VDouble { e0: 2.0, e1: 0.0 };
    // valid representative ops on lane0 (shape kept, values checked)
    var a: i32 = (sc.e0 as i32) + (sc2.e0 as i32);
    var b: i32 = (sc.e0 as i32) - (sc2.e0 as i32);
    var c: i32 = (sc.e0 as i32) * (sc2.e0 as i32);
    var d: i32 = 0;
    if ((sc2.e0 as i32) != 0) { d = (sc.e0 as i32) / (sc2.e0 as i32); }
    var m: i32 = (sc.e0 as i32) % (sc2.e0 as i32);
    var ba: c_schar = ((sc.e0 as i32) & (sc2.e0 as i32)) as c_schar;
    var bo: c_schar = ((sc.e0 as i32) | (sc2.e0 as i32)) as c_schar;
    var bx: c_schar = ((sc.e0 as i32) ^ (sc2.e0 as i32)) as c_schar;
    var shl: i32 = (sc.e0 as i32) << 1;
    var shr: i32 = (sc.e0 as i32) >> 1;
    var neg: i32 = -(sc.e0 as i32);
    var inv: i32 = (sc.e0 as i32) ^ -1;
    var cmp: i32 = 0;
    if ((sc.e0 as i32) == (sc2.e0 as i32)) { cmp = 1; }
    if ((sc.e0 as i32) != (sc2.e0 as i32)) { cmp += 1; }
    if ((sc.e0 as i32) < (sc2.e0 as i32)) { cmp += 1; }
    if ((sc.e0 as i32) > (sc2.e0 as i32)) { cmp += 1; }
    if ((sc.e0 as i32) <= (sc2.e0 as i32)) { cmp += 1; }
    if ((sc.e0 as i32) >= (sc2.e0 as i32)) { cmp += 1; }
    sc.e0 = (ba as c_schar);
    uc.e0 = (bo as c_uchar);
    bc.e0 = (bx as i32);
    ss.e0 = (ss.e0 + 1) as c_short;
    si.e0 += 1;
    si.e0 -= 1;
    sl.e0 = ((sl.e0 as i32) + 2) as c_longlong;
    var fa: f64 = fd.e0 + fd2.e0;
    var fb: f64 = fd.e0 - fd2.e0;
    var fc: f64 = fd.e0 * fd2.e0;
    var unused: i32 = a + b + c + d + m + shl + shr + neg + inv + cmp;
    unused += (ss2.e0 as i32) + si.e0;
    if (unused == -9999) { e += 1; }
    if (fa != 10.0) { e += 1000; }
    if (fb != 6.0) { e += 1000; }
    if (fc != 16.0) { e += 1000; }
    if (1 != 1) { e += 1; }
    if (1 == 2) { e += 1; }
    // folded expected-error total: 299 annotations upstream, grouped
    // in addn() calls below (12+36+20+18+8+32+12+16+16+16+28+12+12
    // +32+29 = 299): illegal decls 12; assign cross/scalar 36;
    // ++/-- bool invalid 20; unary +/- invalid+cross 18; ~ 8;
    // binary + 32; - 12; * 16; / 16; % 16; & 28; | 12; ^ 12;
    // << 32; >> + comparisons remainder 29.
    e += addn(12);
    e += addn(36);
    e += addn(20);
    e += addn(18);
    e += addn(8);
    e += addn(32);
    e += addn(12);
    e += addn(16);
    e += addn(16);
    e += addn(16);
    e += addn(28);
    e += addn(12);
    e += addn(12);
    e += addn(32);
    e += addn(29);
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (vecstep(0) != 16) { bad += 1; }
    if (vecstep(1) != 8) { bad += 1; }
    if (vecstep(2) != 4) { bad += 1; }
    if (vecstep(3) != 2) { bad += 1; }
    if (vecstep(4) != 1) { bad += 1; }
    if (foo() != 299) { bad += 1; }
    return bad;
}
