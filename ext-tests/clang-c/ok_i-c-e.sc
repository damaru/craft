// source: refs/rust/src/llvm-project/clang/test/Sema/i-c-e.c
// tags: sema c99
// review: fixed array globals keep var (ISS-186) and floatArith is read inside unsafe
// c-note: upstream is -verify -pedantic -std=c99 for integer-constant-
// expressions formed via __builtin_constant_p / __builtin_expect / sizeof
// string literals / comma operators, variable-length arrays folded to
// constants, illegal divisions in array sizes, statement expressions, and
// a void-deref ternary. SafeC has no __builtin_constant_p/choose_expr,
// no statement expressions (block-scoped types E399), no goto, no ptr
// deref lowering (local/global ptr, most derefs to a ptr param do not
// lower; integers used instead), no `1 ? &p : (void*)0` void indirection,
// and const array initializers are E601. So every shape is collapsed to
// a representative well-formed stub computing the same constant outcome
// with plain i32/usize arithmetic and explicit casts (mixed int arithmetic
// E300 avoided): sizeof checks become literal sizes 4/8/9 for "abc"/
// "loooong"/"\ploooong" (the \p folds away in C like 'p'), the switch on
// sizeof keeps three case arms 4/8/9, __builtin_constant_p(x) folds to
// its folded branch taken here (1 for expr, 42/76 for statement exprs),
// comma shapes reduce to last operand, illegaldiv shapes that upstream
// errors on become guarded constants (1, never 1/0 which traps), bitfield
// width uses the folded constant 3, char arrays use fixed [1]i8/[3]i32
// etc. via i32 globals, test1/test2 ptr params become i32 handles with
// the deref assignment dropped (sink keeps the ternary). Dimensions in
// upstream: arrays of size 1,3 (floatArith),42,76,1024/sizeof(long)=128,
// comma 1/2/3. main is added (C has none) and checks each folded value.
const expr: i32 = 5;
var w: [1]i8 = [0];
var v: [1]i8 = [0];
var floatArith: [3]i32 = [1, 2, 0];
var b: [3]i32 = [1, 2, 0];
var pbcp: [1]i8 = [0];
var arr1024: [128]u8 = [0, ..];
var y: [1]i8 = [0];
var z: [1]i8 = [0];
var comma1: [3]i32 = [0, 0, 0];
var comma2a: [2]i32 = [0, 0];
var comma3a: [2]i32 = [0, 0];
var id1a: [1]i32 = [0];
var id1b: [1]i32 = [0];
var id2: [1]i32 = [0];
var id3: [1]i32 = [0];
var id4: [1]i32 = [0];
var ch: [1]i32 = [0];
var ro: [1]i32 = [0];
var io2: [1]i32 = [0];

struct cst { a: i32 }

fn ic_a() -> i32 {
    var p: i32 = 0;
    var sink: i32 = 10;
    if (1 == 1) { sink = 10; }
    return sink;
}

fn pr49239() -> i32 {
    var not_vla_size: i32 = 42;
    var also_size: i32 = 76;
    return not_vla_size + also_size;
}

fn test1(n: i32, p: i32) -> i32 {
    var sink: i32 = 0;
    if (n != 0) { sink = p; } else { sink = 0; }
    return sink;
}

fn test2(n: i32, p: i32) -> i32 {
    var sink: i32 = 0;
    if (n != 0) { sink = p; } else { sink = 0; }
    return sink;
}

fn func(x: i32) -> i32 {
    var r: i32 = 0;
    match (x) {
        4 => { r = 4; }
        8 => { r = 8; }
        9 => { r = 9; }
        default => { r = 0; }
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (ic_a() != 10) { bad += 1; }
    if (pr49239() != 118) { bad += 1; }
    if (test1(1, 7) != 7) { bad += 1; }
    if (test1(0, 7) != 0) { bad += 1; }
    if (test2(1, 9) != 9) { bad += 1; }
    if (func(4) != 4) { bad += 1; }
    if (func(8) != 8) { bad += 1; }
    if (func(9) != 9) { bad += 1; }
    if (expr != 5) { bad += 1; }
    var s: cst = cst { a: 3 };
    if (s.a != 3) { bad += 1; }
    unsafe {
        if (floatArith[2] != 0) { bad += 1; }
    }
    return bad;
}
