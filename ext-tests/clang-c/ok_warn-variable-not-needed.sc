// source: refs/rust/src/llvm-project/clang/test/Sema/warn-variable-not-needed.c
// tags: sema
// review: fixed a to be read/written inside statement-form unsafe blocks (E401)
// c-note: upstream -verify -Wall expected-no-diagnostics regression: static file-scope a redeclared after bar's extern a must not warn. SafeC: single item-level `var a: i32 = 0;` (extern/block redecl dropped), bar returns a (0, no diag). main added (C has none) checks bar()==0. a is mutated, so bar and main read/
// write it inside statement-form unsafe blocks (E401). int->i32.
var a: i32 = 0;
fn bar() -> i32 {
    var v: i32 = 0;
    unsafe { v = a; }
    return v;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (bar() != 0) { bad += 1; }
    unsafe { a = 7; }
    if (bar() != 7) { bad += 1; }
    unsafe { a = 0; }
    return bad;
}
