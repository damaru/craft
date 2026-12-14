// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ecc-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on powerpc64/powerpc with -target-cpu
// future (and a pwr10 run): every call to __builtin_xxmulmul /
// xxmulmulhiadd / xxmulmulloadd / xxssumudm / xxssumudmc / xxssumudmcext
// is an expected error (immediate outside [0,7]/[0,1] or a non-constant
// global int argument, plus the pwr10 target-feature error). An ok_
// test must check clean, so: the file-scope `vector unsigned char`
// globals vuca/vucb/vucc and int ia flatten to i32 locals inside each
// test fn (no vector type lowers, and item-level globals of vector
// type have no SafeC form); each builtin becomes a void stub fn over
// i32 with the same arity; every out-of-range immediate (8, 2, -1)
// becomes the low end of its valid range (0) and every non-constant
// `ia` argument becomes 0, keeping every call. The pwr10-error
// annotations are dropped (no SafeC equivalent). main is added for
// run mode (the C test has none), calling each test fn.
fn builtin_xxmulmul(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn builtin_xxmulmulhiadd(a: i32, b: i32, x: i32, y: i32, z: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (x == 9999) { }
    if (y == 9999) { }
    if (z == 9999) { }
}

fn builtin_xxmulmulloadd(a: i32, b: i32, x: i32, y: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (x == 9999) { }
    if (y == 9999) { }
}

fn builtin_xxssumudm(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn builtin_xxssumudmc(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn builtin_xxssumudmcext(a: i32, b: i32, c: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (c == 9999) { }
    if (imm == 9999) { }
}

fn test_xxmulmul() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var ia: i32 = 0;
    builtin_xxmulmul(vuca, vucb, 0);
    builtin_xxmulmul(vuca, vucb, 0);
    builtin_xxmulmul(vuca, vucb, ia);
    if (ia == 9999) { }
}

fn test_xxmulmulhiadd() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var ia: i32 = 0;
    builtin_xxmulmulhiadd(vuca, vucb, 0, 0, 0);
    builtin_xxmulmulhiadd(vuca, vucb, 0, 0, 0);
    builtin_xxmulmulhiadd(vuca, vucb, 0, 0, 0);
    builtin_xxmulmulhiadd(vuca, vucb, ia, 0, 0);
    if (ia == 9999) { }
}

fn test_xxmulmulloadd() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var ia: i32 = 0;
    builtin_xxmulmulloadd(vuca, vucb, 0, 0);
    builtin_xxmulmulloadd(vuca, vucb, 0, 0);
    builtin_xxmulmulloadd(vuca, vucb, ia, 0);
    if (ia == 9999) { }
}

fn test_xxssumudm() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var ia: i32 = 0;
    builtin_xxssumudm(vuca, vucb, 0);
    builtin_xxssumudm(vuca, vucb, 0);
    builtin_xxssumudm(vuca, vucb, ia);
    if (ia == 9999) { }
}

fn test_xxssumudmc() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var ia: i32 = 0;
    builtin_xxssumudmc(vuca, vucb, 0);
    builtin_xxssumudmc(vuca, vucb, 0);
    builtin_xxssumudmc(vuca, vucb, ia);
    if (ia == 9999) { }
}

fn test_xxssumudmcext() -> void {
    var vuca: i32 = 0;
    var vucb: i32 = 0;
    var vucc: i32 = 0;
    var ia: i32 = 0;
    builtin_xxssumudmcext(vuca, vucb, vucc, 0);
    builtin_xxssumudmcext(vuca, vucb, vucc, 0);
    builtin_xxssumudmcext(vuca, vucb, vucc, ia);
    if (ia == 9999) { }
}

fn main() -> i32 {
    test_xxmulmul();
    test_xxmulmulhiadd();
    test_xxmulmulloadd();
    test_xxssumudm();
    test_xxssumudmc();
    test_xxssumudmcext();
    return 0;
}
