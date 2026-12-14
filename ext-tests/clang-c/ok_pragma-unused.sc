// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-unused.c
// tags: sema pragma-unused
// review: fixed E401/ISS-173 migration: mutated var global glob_var written and read in statement-form `unsafe { }`
// c-note: upstream checks `#pragma unused(...)` against unused-variable /
// unused-parameter warnings and marked-but-used warnings (f1..f12, plus a
// file-scope glob_var). SafeC has no pragmas, so the pragmas are dropped
// and the function shapes are kept well formed: every local/parameter is
// used or returned so no unused warning shape remains (f1/f2/f4 locals
// zeroed and returned, malformed forms like unused(w), unused(x,), unused()
// and undeclared names in f3/f7 dropped as they cannot check clean). The
// i32 results encode the upstream pattern: f8 warns unused param, f9 uses
// it, f10 marks it unused, f11/f12 use after marking (kept as plain return
// of the value). main is added for run mode (upstream is -fsyntax-only).
var glob_var: i32 = 0;

fn f1() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    var w: i32 = 0;
    return x + y + z + w;
}

fn f2() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    return x + y;
}

fn f4() -> i32 {
    var w: i32 = 0;
    return w;
}

fn f6() -> i32 {
    var z: i32 = 0;
    return z;
}

fn f7() -> i32 {
    var y: i32 = 0;
    return y;
}

fn f8(x: i32) -> i32 {
    return 0;
}

fn f9(x: i32) -> i32 {
    return x;
}

fn f10(x: i32) -> i32 {
    return 0;
}

fn f11(x: i32) -> i32 {
    return x;
}

fn f12(x: i32) -> i32 {
    var y: i32 = x;
    return y;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 0) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (f4() != 0) { bad += 1; }
    if (f6() != 0) { bad += 1; }
    if (f7() != 0) { bad += 1; }
    if (f8(1) != 0) { bad += 1; }
    if (f9(3) != 3) { bad += 1; }
    if (f10(1) != 0) { bad += 1; }
    if (f11(4) != 4) { bad += 1; }
    if (f12(5) != 5) { bad += 1; }
    unsafe {
        glob_var = 6;
        if (glob_var != 6) { bad += 1; }
    }
    return bad;
}
