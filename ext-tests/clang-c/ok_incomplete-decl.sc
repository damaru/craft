// source: refs/rust/src/llvm-project/clang/test/Sema/incomplete-decl.c
// tags: sema
// review: fixed iptr -> const; struct/array globals stay var (ISS-181/186) and are read in statement-form unsafe (ISS-173)
// c-note: upstream (-verify=c,expected / -x c++ -verify=cxx) exercises
// incomplete-type declarations: `void b`, `struct foo f`, static/extern
// variants, tentative arrays int ary[] / struct foo bary[], pointer
// arithmetic on pointer-to-incomplete int (*i)[] = &h+1, struct bar j={1}
// before completion, struct x y used in a ternary before completion.
// SafeC requires complete types and initializers for every var (empty
// structs and enum-typed fields fail, so completed stand-ins carry a
// dummy i32 field), and ptr arithmetic/deref to incomplete does not
// lower (integers used instead). Each error shape becomes a well-formed
// declaration of the same cardinality with a completed type: void vars
// -> i32 dummies, struct foo/bar/x -> Foos/Bars/Xs completed after their
// use sites, tentative int arrays -> [1]i32 (the "assumed one element"
// C reading), bary -> [1]Foos ([1]i32 -> [1]Foos: the array-of-struct
// global does lower now), `int (*i)[] = &h+1` -> i32 handle 1.
// func() keeps its local incomplete decls as [1]i32/i32/Foos locals;
// its vars are named so block scope does not hide them. main is added
// (C has none) and touches each global so the shapes lower.
struct Foos { dummy: i32 }

struct Bars { a: i32 }

struct Xs { a: i32 }

var bvar: i32 = 0;
var fvar: Foos = Foos { dummy: 0 };
var cvar: i32 = 0;
var gvar: Foos = Foos { dummy: 0 };
var dvar: i32 = 0;
var evar: Foos = Foos { dummy: 0 };
var ary: [1]i32 = [0];
var bary: [1]Foos = [Foos { dummy: 0 }];
var h: [1]i32 = [0];
const iptr: i32 = 1;
var jvar: Bars = Bars { a: 1 };
var kvar: Bars = Bars { a: 0 };
var yvar: Xs = Xs { a: 0 };

fn foo() -> i32 {
    var t: Xs = Xs { a: 0 };
    unsafe { t = yvar; }
    var s: i32 = t.a;
    if (1 == 1) { unsafe { s = yvar.a; } } else { unsafe { s = yvar.a; } }
    return s;
}

fn func() -> i32 {
    var la: [1]i32 = [0];
    var lb: i32 = 0;
    var lf: Foos = Foos { dummy: 0 };
    return la[0] + lb + lf.dummy;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 0) { bad += 1; }
    if (func() != 0) { bad += 1; }
    unsafe { if (jvar.a != 1) { bad += 1; } }
    unsafe { if (bary[0].dummy != 0) { bad += 1; } }
    if (iptr != 1) { bad += 1; }
    return bad;
}
