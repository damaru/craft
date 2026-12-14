// source: refs/rust/src/llvm-project/clang/test/Sema/avr-flash.c
// tags: sema
// review: fixed c-note said "all five" arrays; there are six (a0..a5)
// c-note: upstream (-triple avr, -target-cpu at90s8515) checks that
// __flash (and __flash1..__flash5) are recognised only on supporting CPUs:
// a0 is OK, a1..a5 are expected-error "unknown type name '__flashN'".
// SafeC has no AVR address spaces, so __flash is dropped and all six
// arrays become plain locals with the same initializers; the unknown-type
// errors are thus made well formed (ok_ cannot keep them). main is added
// (C test has none) and calls foo with in-range indices.
fn foo(n: i32) -> i32 {
    var a0: [2]i32 = [4, 6];
    var a1: [2]i32 = [4, 6];
    var a2: [2]i32 = [4, 6];
    var a3: [2]i32 = [4, 6];
    var a4: [2]i32 = [4, 6];
    var a5: [2]i32 = [4, 6];
    return a0[n] + a1[n] + a2[0] + a3[1] + a4[0] + a5[1];
}

fn main() -> i32 {
    if (foo(0) != 28) { return 1; }
    if (foo(1) != 32) { return 2; }
    return 0;
}
