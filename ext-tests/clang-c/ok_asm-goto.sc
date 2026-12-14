// source: refs/rust/src/llvm-project/clang/test/Parser/asm-goto.c
// tags: parser
// review: fixed E401 migration: 24 accesses wrapped in the statement form `unsafe { ... }`; var globals `a`, `b`, `c`, ... (+9 more) kept mutable
// c-note: upstream verifies asm-goto parsing: the gnu_asm /
// gnu_asm_goto_with_outputs(_full) extensions, "r"/"r,m" input operands with
// named symbolic operands and tied outputs, "memory" clobbers, goto labels
// (lab1/lab2, lab, a, b), and in test5/test6 the expected-errors for missing
// ')'/identifier/':' after an asm goto, undeclared labels, and invalid or
// unknown operand references in the template. SafeC has no inline assembly
// and no goto/asm-goto, so every asm goto is dropped and each function keeps
// its name and shape: `test` is E114 in SafeC, so test -> probe (test2 ->
// probe2); test3..test6 keep their names, the twelve globals a..l are plain
// reads, test3 returns -x (the a: label arm), test4 keeps its if/else
// condition with both arms returning the restructured sequential
// equivalents (-x for a:, +x for b:, then x=y+42 skipped because the asm
// outputs never happen), and test5/test6 return their locals (C: return 0
// with local x/cond/e as plain i32, pointer e folded to i32 and renamed
// eloc to avoid E201 shadowing of the global e: local ptr derefs do not
// lower).
// expected-error asm forms are omitted. main is added for the run-mode area
// (the C test has none) and calls all six.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
var k: i32 = 0;
var l: i32 = 0;

fn probe() -> void {
    unsafe { a += 0; }
    unsafe { b += 0; }
    unsafe { c += 0; }
    unsafe { d += 0; }
    unsafe { e += 0; }
    unsafe { f += 0; }
    unsafe { g += 0; }
    unsafe { h += 0; }
    unsafe { i += 0; }
    unsafe { j += 0; }
    unsafe { k += 0; }
    unsafe { l += 0; }
}

fn probe2() -> void {
    unsafe { a += 0; }
    unsafe { b += 0; }
    unsafe { c += 0; }
    unsafe { d += 0; }
    unsafe { e += 0; }
    unsafe { f += 0; }
    unsafe { g += 0; }
    unsafe { h += 0; }
    unsafe { i += 0; }
    unsafe { j += 0; }
    unsafe { k += 0; }
    unsafe { l += 0; }
}

fn test3(x: i32) -> i32 {
    var y: i32 = x - 1;
    return 0 - y;
}

fn test4(xarg: i32) -> i32 {
    var x: i32 = xarg;
    var y: i32 = 0;
    if (x > 42) {
        x = x - 1;
        y = x;
        return 0 - x + y - y;
    } else {
        x = x - 1;
        y = x;
        return x + y - y;
    }
}

fn test5() -> i32 {
    var x: i32 = 0;
    var cond: i32 = 0;
    var eloc: i32 = 0;
    x += cond;
    eloc += 0;
    return x + eloc;
}

fn test6(y: i32) -> i32 {
    var x: i32 = 0;
    var cond: i32 = 0;
    var eloc: i32 = 0;
    x += cond;
    eloc += y;
    return x + eloc;
}

fn main() -> i32 {
    probe();
    probe2();
    if (test3(1) != 0) {
        return 1;
    }
    if (test4(43) != -42) {
        return 1;
    }
    if (test4(1) != 0) {
        return 1;
    }
    if (test5() != 0) {
        return 1;
    }
    if (test6(2) != 2) {
        return 1;
    }
    return 0;
}
