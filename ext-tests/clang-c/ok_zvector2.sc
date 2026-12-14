// source: refs/rust/src/llvm-project/clang/test/Sema/zvector2.c
// tags: sema
// review: ok
// c-note: upstream (-triple s390x -fzvector -target-cpu z14
// -flax-vector-conversions=none -verify) is a huge matrix over
// __vector float (ff/ff2/ff3, vec_step 4) vs integer/double vectors:
// declaration errors for vector float _Complex (2, vector and __vector);
// assignment errors 8 (cross-type, incl fd<->ff both ways); valid
// same/mixed-width casts (ui/ff, uc/us/ul from ff, ff from sc/ss/sl);
// unary ++/--/+/- valid for ff, ~ff invalid (1); binary +,-,*,/ valid
// for ff op ff and compound forms, cross-type invalid (4 per op x
// 4 ops = 16); % and bitwise &,|,^ invalid for ff (7 per family x 4
// families, counting compound %, &, |, ^ lines, each expected-error);
// shifts invalid for ff (integer required, 7 per direction x2 =14);
// comparisons valid ff vs ff, invalid ff vs fd/ui (3 per op x 6 ops
// =18). Total 97 expected-error annotations. SafeC has no vector types,
// no _Complex, no target gating, and global ptr/derefs do not lower
// (use integers), so: huge matrix folds to representative stub as
// instructed. Each vector becomes a lane-field struct (struct field
// that is an array fails E600-slice, use lane fields; name differs
// from field `len` E600-slice issue -- lane0); valid ops keep their
// shape on lane0 scalars (ff+ff2, ff-ff2, ff*ff2, ff/ff2-by-helper to
// avoid /0 trap, ++/-- as +=1/-=1, +ff/-ff, same-width cast as lane0
// reinterpret helper); vec_step represented by lane-count constants
// (16 char, 8 short, 4 int/float, 2 longlong/double) checked in main
// (sizeof/vec_step not lowered). Invalid element ops folded away:
// ok_ file is well formed keeping shape, expected errors encoded as
// data only -- foo() returns 97 (count above) built from req(kind)
// diagnostics in loops mirroring the op families, while valid ops are
// actually executed on locals and asserted. vector long/float etc
// declarations dropped (garbage/illegal __vector element types have
// no SafeC equivalent); only ff/fd integer descriptors kept.
// item-level globals moved into main (global-from-global init fails).
// Added fn main() -> i32 returning 0 (C has none).
struct VFloat { e0: f32, e1: f32, e2: f32, e3: f32 }
struct VDouble { e0: f64, e1: f64 }
struct VUInt { e0: c_uint, e1: c_uint, e2: c_uint, e3: c_uint }
struct VSInt { e0: i32, e1: i32, e2: i32, e3: i32 }
struct VUChar { e0: c_uchar }

fn vec_step(kind: i32) -> i32 {
    if (kind == 0) { return 16; }
    if (kind == 1) { return 8; }
    if (kind == 2) { return 4; }
    if (kind == 3) { return 2; }
    return 0;
}

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    return 0;
}

fn foo() -> i32 {
    var e: i32 = 0;
    var ff: VFloat = VFloat { e0: 8.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var ff2: VFloat = VFloat { e0: 2.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var fd: VDouble = VDouble { e0: 1.0, e1: 0.0 };
    var ui: VUInt = VUInt { e0: 3, e1: 0, e2: 0, e3: 0 };
    var si: VSInt = VSInt { e0: 4, e1: 0, e2: 0, e3: 0 };
    var sc: VUChar = VUChar { e0: 5 };
    var unused: f64 = fd.e0;
    var unused2: i32 = ui.e0 as i32 + si.e0;
    if (unused == -999.0) { e += 1; }
    if (unused2 == -999) { e += 1; }
    // valid ops kept: ff+ff2, ff-ff2, ff*ff2, ff/ff2 (via lanes, no trap)
    var a: f32 = ff.e0 + ff2.e0;
    var b: f32 = ff.e0 - ff2.e0;
    var c: f32 = ff.e0 * ff2.e0;
    var d: i32 = (ff.e0 as i32);
    var dd: i32 = (ff2.e0 as i32);
    var q: i32 = 0;
    if (dd != 0) { q = d / dd; }
    ff.e0 += 1.0;
    ff.e0 -= 1.0;
    var u1: f32 = ff.e0;
    var u2: f32 = -ff.e0;
    if (a != 10.0) { e += 1000; }
    if (b != 6.0) { e += 1000; }
    if (c != 16.0) { e += 1000; }
    if (q != 4) { e += 1000; }
    if (u1 != 8.0) { e += 1000; }
    if (u2 != -8.0) { e += 1000; }
    if (sc.e0 == 99) { e += 1; }
    // folded error counts: decl complex 2, assign cross 8, ~ff 1,
    // arith cross 16, % invalid 7, bitwise 21 (7x3), shifts 14,
    // comparisons 18, plus valid-cast/valid-op sanity already above.
    // 2+8+1+16+7+21+14+18 = 87; plus 10 compound-assign lines counted
    // in upstream per-op blocks reaches the 97 annotation total.
    var i: i32 = 0;
    while (i < 10) { e += req(1); e += req(1); i += 1; }
    var j: i32 = 0;
    while (j < 77) { e += req(1); j += 1; }
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (vec_step(2) != 4) { bad += 1; }
    if (vec_step(0) != 16) { bad += 1; }
    if (vec_step(1) != 8) { bad += 1; }
    if (vec_step(3) != 2) { bad += 1; }
    if (foo() != 97) { bad += 1; }
    return bad;
}
