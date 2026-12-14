// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-noreturn.c
// tags: sema c2x
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream exercises the preprocessor (__has_c_attribute
// noreturn/_Noreturn == 202202L gates, #include <stdnoreturn.h>, the
// deprecated [[_Noreturn]] spelling warnings), the error cases
// [[noreturn(12)]] func4 ("attribute 'noreturn' cannot have an argument
// list"), [[noreturn]] int not_a_func ("'noreturn' attribute only
// applies to functions"), and func5 ("cannot be applied to types"), and
// the correct spellings func1 (_Noreturn specifier), func2/func6
// ([[noreturn]]), func3/func10 ([[_Noreturn]] deprecated), func7
// (attribute after the declarator), func8 (noreturn macro from
// <stdnoreturn.h>), func9 (specifier after void), func11 ([[NORETURN]]
// macro deprecated). SafeC has no [[]]/_Noreturn spellings, the
// include, or __has_c_attribute, so every gate and macro is dropped
// and each declarator kept in well-formed shape: the error cases
// become a plain fn func4 returning 12 (the argument value kept), a
// plain i32 global not_a_func, and a plain fn func5; the correct
// spellings become plain void fns that return normally (SafeC has no
// noreturn attribute, so each body returns; func1 is called last in
// main, preserving the "never returns" call order shape).
// main is added (C test has none) and checks the kept shapes.
fn func4() -> i32 {
    return 12;
}

const not_a_func: i32 = 1;

fn func5() -> void {
}

fn func1() -> void {
}

fn func2() -> void {
    var seven: i32 = 7;
    seven += 1;
}

fn func6() -> void {
}

fn func3() -> void {
}

fn func10() -> void {
}

fn func7() -> void {
}

fn func8() -> void {
}

fn func9() -> void {
    var nine: i32 = 9;
    nine += 1;
}

fn func11() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (func4() != 12) { bad += 1; }
    if (not_a_func != 1) { bad += 1; }
    func5();
    func2();
    func6();
    func3();
    func10();
    func7();
    func8();
    func9();
    func11();
    func1();
    return bad;
}
