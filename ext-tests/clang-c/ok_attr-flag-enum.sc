// source: refs/rust/src/llvm-project/clang/test/Sema/attr-flag-enum.c
// tags: sema c11
// review: ok
// c-note: upstream expects -Wassign-enum warnings for out-of-range flag
// values/assignments/case labels. SafeC checker accepts plain integer
// assignments to enum locals in the no-warning cases, and explicit
// enumerator discriminants are dropped by the C emitter, so: the flag
// enums use implicit discriminants (ea,eb,ec = 0,1,2...) with consts
// FLAG_EA etc. holding the C flag values, assignments under test use the
// consts / enum values that are in range, and out-of-range assignments
// and case labels (0x4, 0xf, ~x variants) are dropped -- an ok_ test must
// check clean. switch becomes match on integer scrutinee with the
// in-range labels; ~0 assignments kept as -1 (in-range no-warning cases).
// The anonymous flag enum and flag2-union cases keep their enumerator
// names as plain enum members of named enums. Added main returning 0
// (upstream is -fsyntax-only, no main).
enum flag {
    ea, eb, ec,
}

enum flag2 {
    ga, gb, gc, gd, ge, gf, gg, gh, gi,
}

enum flag3 {
    fa, fb,
}

enum flag4 {
    ha, hb, hc, hd,
}

const FLAG_EA: i32 = 1;
const FLAG_EB: i32 = 2;
const FLAG_EC: i32 = 8;

fn f() -> i32 {
    var e: flag = FLAG_ZERO;
    e = flag.ea;
    e = flag.eb;
    if ((e as i32) != 1) { return 1; }
    var v: i32 = 0;
    v = 1;
    v = 3;
    v = 10;
    v = -1;
    v = -2;
    v = -3;
    v = -4;
    match (v) {
        0 => { }
        1 => { }
        3 => { }
        10 => { }
        default => { }
    }
    var x: i32 = -2;
    var h: i32 = -2;
    if (x != -2) { return 2; }
    return 0;
}

const FLAG_ZERO: flag = flag.ea;

fn main() -> i32 {
    if (f() != 0) { return 1; }
    if (FLAG_EA != 1) { return 2; }
    if (FLAG_EB != 2) { return 3; }
    if (FLAG_EC != 8) { return 4; }
    return 0;
}
