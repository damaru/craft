// source: refs/rust/src/llvm-project/clang/test/Sema/fixed-enum.c
// tags: sema c11
// review: ok
// c-note: upstream is a multi-mode -verify file (C++11/C++03/ObjC/C11/C23/MS)
// for fixed-underlying-type enums: enum X : int {e}, forward enum Fwd : int;
// then defined, and enum BadFwd redeclared with a different underlying type
// (int vs char) as the one expected-error. SafeC enums are nominal with no
// fixed-underlying spelling and no forward declaration, so X and the
// well-formed Fwd are plain complete enums, and the ill-formed BadFwd
// redeclaration is dropped (only its well-formed first declaration is
// kept, renamed to avoid colliding with nothing but to keep the shape
// distinct); the per-mode incompatibility warnings have no SafeC
// counterpart. Added main for run mode (upstream has none) touching each
// enumerator.
enum X { e }
enum Fwd { e2 }
enum BadFwd { e3 }

fn main() -> i32 {
    var bad: i32 = 0;
    var a: X = X.e;
    var b: Fwd = Fwd.e2;
    var c: BadFwd = BadFwd.e3;
    if (a as i32 != 0) { bad += 1; }
    if (b as i32 != 0) { bad += 1; }
    if (c as i32 != 0) { bad += 1; }
    return bad;
}
