// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate-mips.c
// tags: sema target mips
// review: fixed added the missing main so the file links
// c-note: expected-no-diagnostics upstream for the default (hard-float) run:
// the asm input constraint "f" accepts a float on mips64. SafeC's asm
// statement is not typed yet (E399), so the asm is dropped and the function
// keeps the float local it validated; the C constraint check has no SafeC
// equivalent.
fn test_f(p: f32) -> void {
    var result: f32 = p;
}

fn main() -> i32 {
    test_f(1.0);
    return 0;
}
