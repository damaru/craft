// source: refs/rust/src/llvm-project/clang/test/Sema/arm-asm.c
// tags: sema arm
// review: ok
// c-note: upstream exercises ARM inline assembly and its output-constraint and
// clobber-list diagnostics. SafeC has no inline assembly, no asm constraints,
// no register variables and no asm clobber lists, so every `asm` is dropped and
// each function keeps its C signature and locals with a plain equivalent
// operation: f sets Val, test_64bit_r initialises foo/bar, and
// test_clobber_conflict touches x. main is added for the run-mode area.
fn f() -> void {
    var Val: i32 = 0;
    Val = Val + 1;
}

fn test_64bit_r() -> void {
    var foo: c_longlong = 0;
    var bar: c_longlong = 0;
    foo = foo + bar;
}

fn test_clobber_conflict() -> void {
    var x: i32 = 0;
    x = x + 1;
    x = x + 1;
    x = x + 1;
}

fn main() -> i32 {
    f();
    test_64bit_r();
    test_clobber_conflict();
    return 0;
}
