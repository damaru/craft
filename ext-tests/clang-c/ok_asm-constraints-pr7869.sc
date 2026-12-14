// source: refs/rust/src/llvm-project/clang/test/Parser/asm-constraints-pr7869.c
// tags: parser
// review: fixed E401 migration: 48 accesses wrapped in the statement form `unsafe { ... }`; var globals `a`, `b`, `c`, ... (+9 more) kept mutable
// c-note: expected-no-diagnostics upstream (plain -cc1 run). SafeC has no
// inline assembly and no asm constraints, so every __asm__ statement is
// dropped; the twelve C globals a..l become item-level i32 vars and each
// f1..f4 keeps its name and a plain touch of the operands the constraint
// strings named: f1 "+r" read-write, f2 "+r,m" read-write register-or-memory,
// f3 "=r" outputs tied to "[a]"style inputs, f4 "=r,m" outputs with
// "[a],m" inputs. main is added for the run-mode area (the C test has none)
// and calls all four functions.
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

fn f1() -> void {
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

fn f2() -> void {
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

fn f3() -> void {
    unsafe { a = a; }
    unsafe { b = b; }
    unsafe { c = c; }
    unsafe { d = d; }
    unsafe { e = e; }
    unsafe { f = f; }
    unsafe { g = g; }
    unsafe { h = h; }
    unsafe { i = i; }
    unsafe { j = j; }
    unsafe { k = k; }
    unsafe { l = l; }
}

fn f4() -> void {
    unsafe { a = a; }
    unsafe { b = b; }
    unsafe { c = c; }
    unsafe { d = d; }
    unsafe { e = e; }
    unsafe { f = f; }
    unsafe { g = g; }
    unsafe { h = h; }
    unsafe { i = i; }
    unsafe { j = j; }
    unsafe { k = k; }
    unsafe { l = l; }
}

fn main() -> i32 {
    f1();
    f2();
    f3();
    f4();
    return 0;
}
