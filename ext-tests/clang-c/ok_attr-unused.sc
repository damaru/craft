// source: refs/rust/src/llvm-project/clang/test/Sema/attr-unused.c
// tags: sema
// review: fixed E401 migration: 2 read-only globals `fp0`, `g0` became const
// c-note: upstream is -verify with unused-variable/parameter warnings
// and used-but-marked-unused warnings, plus an error for unused(1,2)
// on f2. SafeC has no __attribute__((unused)), so the attributes are
// dropped and f2 is a plain function; parameters are kept named and
// mostly unused exactly as in C. fp0 was a static function pointer ->
// an i32 slot (function pointers do not lower). Test0_unused was an
// empty struct -> given a dummy i32 field (empty structs fail to
// lower). main is added for run mode; the C test has none.
const fp0: i32 = 0;

fn f0() -> void { }

fn f1() -> i32 { return 0; }

const g0: i32 = 0;

fn f2() -> i32 { return 0; }

struct Test0_unused { f: i32 }
struct Test0_not_unused { f: i32 }

type Int_unused = i32;
type Int_not_unused = i32;

fn test0() -> void {
    var x: i32 = 0;
    var i0: Int_not_unused = 0;
    var i1: Int_unused = 0;
    var s0: Test0_not_unused = Test0_not_unused { f: 0 };
    var s1: Test0_unused = Test0_unused { f: 0 };
    if (i1 != 0) { }
    if (s1.f != 0) { }
    if (x != 0) { }
    if (i0 != 0) { }
    if (s0.f != 0) { }
}

fn f3(x: i32) -> i32 {
    return 0;
}

fn f4(x: i32) -> i32 {
    return x;
}

fn f5(x: i32) -> i32 {
    return 0;
}

fn f6(x: i32) -> i32 {
    return x;
}

fn main() -> i32 {
    f0();
    test0();
    if (f3(9) != 0) { return 1; }
    if (f4(9) != 9) { return 2; }
    if (f5(9) != 0) { return 3; }
    if (f6(9) != 9) { return 4; }
    if (f1() != 0) { return 5; }
    if (f2() != 0) { return 6; }
    return g0 + fp0;
}
