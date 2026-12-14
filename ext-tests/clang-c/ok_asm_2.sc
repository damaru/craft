// source: refs/rust/src/llvm-project/clang/test/Sema/asm.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `r2` became const; 4 accesses wrapped in the statement form `unsafe { ... }`; var globals `r0`, `r1`, `test16_baz` kept mutable
// c-note: upstream is a large -verify matrix of inline-asm semantic checks:
// invalid asm inputs/outputs (void, non-lvalues, bit-fields), constraint
// spellings ("[foo", "", "0", "[g]", "1[foo]"), tied-operand matching
// ("0"), clobber lists and register-name validation ("foo", "204", "-1",
// register variables %rcx/%rax and their conflicts), wide-string asm
// templates/constraints, symbolic-name and %-escape validation in templates,
// output-constraint grammar for the i/n/F/E families (only a secondary
// letter makes =x/+x valid; the bare/duplicate forms are expected-errors),
// the "+&"/"+#" invalid forms, tied-operand duplicate detection, duplicate
// asm operand names ("lab", expected-errors in test18), operand-number
// errors (%l0, %l3/%l5), aggregate/vector operand sizes in test19 (struct
// sizes 16/32/64/96/128, union, _Complex, ext_vector_type), and matching-type
// checks in test20 (char/double/float/ext_vector "t" outputs). SafeC has no
// inline assembly, no constraints, no register variables and no asm labels,
// so every asm is dropped and each function keeps its name, signature locals
// folded to scalars, and a plain touch: f keeps i and the symbolic-name
// output/input shape as plain assignments, clobbers/test4 (pointer addr
// folded to an i32 dummy, its derefs to plain values)/test5/test6/asm_string_
// tests/test8/test9/test11 (_Bool -> i32 0/1, bool locals do not lower)/
// test12/test13/test16 (bit-field struct -> plain i32 fields, vector b ->
// [4]i32)/test17/test19/test20 all reduce to local touches with returns where
// C returns (test7/test15/test17/f_output_constraint* return a local,
// test19/test20 return void). test14's incomplete struct S* is dropped with
// the asm (no deref survives). struct foo/test16_foo/st_* layouts become
// plain named structs with i32 fields (nested arrays would not lower), the
// register globals r0/r1/r2/test16_baz become plain vars, and the "t"
// float/char/vector matching in test20 is recorded only in this note: each
// pair becomes two plain assignments. ok_ must check clean, so every
// expected-error/warning form above is omitted and only the well-formed
// shapes (assignments, returns, locals) remain. main is added for the
// run-mode area (the C test has none) and calls every function.
struct foo {
    a: i32
}

struct test16_foo {
    field1: c_uint,
    field2: c_uint,
    field3: c_uint
}

struct st_size64 {
    a: i32,
    b: c_char
}

struct st_size96 {
    a: i32,
    b: i32,
    c: i32
}

struct st_size16 {
    a: c_char,
    b: c_char
}

struct st_size32 {
    a: c_char,
    b: c_char,
    c: c_char,
    d: c_char
}

struct st_size128 {
    a: i32,
    b: i32,
    c: i32,
    d: i32
}

struct un_size96 {
    a0: i32,
    a1: i32,
    a2: i32,
    b0: c_char
}

var r0: i32 = 0;
var r1: c_longlong = 0;
const r2: i32 = 0;
var test16_baz: i32 = 0;

fn f() -> void {
    var i: i32 = 0;
    i = i + 2;
    i = i;
    i = i;
}

fn clobbers() -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    var clobber_conflict: i32 = 0;
    var no_clobber_conflict: i32 = 0;
    a += b;
    a += c;
    clobber_conflict += no_clobber_conflict;
    no_clobber_conflict += clobber_conflict;
}

fn test3() -> void {
    var x: i32 = 0;
    x += 0;
}

fn test4(addr: i32) -> void {
    var v: i32 = addr;
    v += 0;
    v += 0;
}

fn test5() -> void {
    var v: i32 = 8;
    v += 0;
}

fn test6(i: c_long) -> void {
    var v: c_long = i;
    v += 0;
}

fn asm_string_tests(i: i32) -> void {
    var v: i32 = i;
    v += 0;
}

fn test7(b: c_ulonglong) -> i32 {
    var a: i32 = 0;
    a += b as i32;
    return a;
}

fn test8(i: i32) -> void {
    var v: i32 = i;
    v += 0;
}

fn test9(i: i32) -> void {
    var v: i32 = i;
    v += 0;
    v += 0;
}

fn test10() -> void {
    var g: i32 = 0;
    var gg: i32 = 0;
    var a: i32 = 0;
    var aa: i32 = 0;
    var r: i32 = 0;
    var rr: i32 = 0;
    var rrr: i32 = 0;
    g += gg;
    a += aa;
    r += rr;
    r += rrr;
}

fn test11() -> void {
    var b: i32 = 0;
    b = 0;
    b += 5;
}

fn test12() -> void {
    var cc: i32 = 0;
    cc += 0;
}

fn test13() -> void {
    var esp: i32 = 0;
    esp += 0;
}

fn test15() -> f64 {
    var ret: f64 = 0.0;
    ret += 0.0;
    return ret;
}

fn iOutputConstraint(xarg: i32) -> void {
    var x: i32 = xarg;
    x += 0;
    x += 1;
    x += 2;
    x += 3;
    x += 4;
}

fn f_output_constraint() -> f64 {
    var result: f64 = 0.0;
    result += 0.0;
    return result;
}

fn f_output_constraint_2() -> f64 {
    var result: f64 = 0.0;
    result += 0.0;
    return result;
}

fn fn1() -> void {
    var l: i32 = 0;
    l = l;
}

fn fn2() -> void {
    var l: i32 = 0;
    l += 0;
}

fn fn3() -> void {
    var l: i32 = 0;
    l += 0;
}

fn fn4() -> void {
    var l: i32 = 0;
    l += 0;
}

fn fn5() -> void {
    var l: i32 = 0;
    l += 0;
}

fn fn6() -> void {
    var a: i32 = 0;
    a += 0;
    a += 0;
}

fn test16() -> void {
    var a: test16_foo = test16_foo { field1: 0, field2: 0, field3: 0 };
    var b: [4]i32 = [0, 0, 0, 0];
    var t2: c_uint = 5;
    var t3: c_uint = 0;
    a.field2 = t2;
    a.field3 = t3;
    b[2] = 5;
    b[3] = 0;
    unsafe { test16_baz += 0; }
    unsafe { test16_baz += 0; }
}

fn test17(t0: i32) -> i32 {
    var r0l: i32 = 0;
    var r1l: i32 = 0;
    r0l += t0;
    r1l += t0;
    return r0l + r1l;
}

fn test18() -> void {
    var x: i32 = 0;
    var x1: i32 = 0;
    x += 0;
    x += 0;
    x1 += x;
}

fn test19(x: c_longlong) -> void {
    var a: st_size64 = st_size64 { a: 0, b: 0 };
    var b: st_size96 = st_size96 { a: 0, b: 0, c: 0 };
    var c: st_size16 = st_size16 { a: 0, b: 0 };
    var d: st_size32 = st_size32 { a: 0, b: 0, c: 0, d: 0 };
    var e: st_size128 = st_size128 { a: 0, b: 0, c: 0, d: 0 };
    var floc: [16]c_char = [0, ..];
    var g: [8]c_char = [0, ..];
    var h: un_size96 = un_size96 { a0: 0, a1: 0, a2: 0, b0: 0 };
    var iv: c_longlong = x;
    var j: [4]i32 = [0, 0, 0, 0];
    a.a += 1;
    b.a += 1;
    c.a += 0;
    d.a += 0;
    e.a += 0;
    floc[0] = 0;
    g[0] = 0;
    h.a0 += 0;
    iv += 0;
    j[0] += 0;
}

fn test20(x: c_char) -> void {
    var d: f64 = 0.0;
    var floc: f32 = 0.0;
    var a: st_size64 = st_size64 { a: 0, b: 0 };
    var v: [2]i32 = [0, 0];
    d += x as i32 as f64;
    d += floc as f64;
    floc = d as f32;
    a.a += 0;
    v[0] += 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    f();
    clobbers();
    test3();
    test4(7);
    test5();
    test6(3);
    asm_string_tests(4);
    if (test7(5) != 5) {
        bad += 1;
    }
    test8(6);
    test9(7);
    test10();
    test11();
    test12();
    test13();
    if (test15() != 0.0) {
        bad += 1;
    }
    iOutputConstraint(8);
    if (f_output_constraint() != 0.0) {
        bad += 1;
    }
    if (f_output_constraint_2() != 0.0) {
        bad += 1;
    }
    fn1();
    fn2();
    fn3();
    fn4();
    fn5();
    fn6();
    test16();
    if (test17(9) != 18) {
        bad += 1;
    }
    test18();
    test19(10);
    test20(65);
    unsafe { r0 += r2; }
    unsafe { r1 += 0; }
    return bad;
}
