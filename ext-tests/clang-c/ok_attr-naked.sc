// source: refs/rust/src/llvm-project/clang/test/Sema/attr-naked.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `a`, `x`, `y` became const; 2 accesses wrapped in the statement form `unsafe { ... }` (2 of them whole function bodies, where a local initialiser reads the global)
// c-note: upstream expects a warning for naked on a variable, an error for
// naked(2), errors for non-ASM statements in naked functions, errors for
// parameter references in naked asm constraints, and no diagnostics for
// the asm-only bodies (including register-asm locals). SafeC has no
// attributes and no inline asm, so each function becomes a plain fn with
// its C signature: asm bodies become empty (or return the C value where
// the C body has one, t3/t4 -> 42), the offending non-asm bodies (t3's
// return is kept as its value, t10's local, t11/t12's register locals)
// become ordinary locals/returns, and parameter-referencing asm operands
// (t8/t9) become plain parameter use. The variable `a` becomes a global
// var and extern x/y become global vars. Added main returning 0
// (upstream is -fsyntax-only, no main).
const a: i32 = 0;

const x: i32 = 0;

const y: i32 = 0;

fn t0() -> i32 {
    return 0;
}

fn t1() -> void {
}

fn t2() -> void {
}

fn t3() -> i32 {
    return 42;
}

fn t4() -> i32 {
    return 42;
}

fn t5(xp: i32) -> i32 {
    return xp;
}

fn t6() -> void {
}

fn t7() -> void {
}

fn t8(z: i32) -> i32 {
    return z;
}

fn t9(z: i32) -> i32 {
    return z;
}

fn t10() -> void {
    var v: i32 = 0;
    if (v != 0) { }
}

fn t11() -> i32 {
    unsafe {
        var v: i32 = x;
        return v;
    }
}

fn t12() -> i32 {
    unsafe {
        var v: i32 = x;
        return v;
    }
}

fn t13() -> void {
    var v: i32 = 0;
    var w: i32 = 0;
    var u: i32 = 0;
    if (v + w + u != 0) { }
}

fn main() -> i32 {
    if (t3() != 42) { return 1; }
    if (t4() != 42) { return 1; }
    if (t5(3) != 3) { return 1; }
    t0();
    t1();
    t6();
    t7();
    t10();
    t13();
    return 0;
}
