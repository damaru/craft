// source: refs/rust/src/llvm-project/clang/test/Sema/warn-freestanding-complex.c
// tags: sema
// review: ok
// c-note: upstream is -ffreestanding -pedantic -verify: a single
// float _Complex parameter draws "complex numbers are an extension in
// a freestanding C99 implementation". SafeC has no _Complex type and
// no freestanding diagnostic, so the complex parameter becomes a
// (re, im) f32 pair and foo() returns 1 for "the freestanding-complex
// warning fires on this declaration" (it fires on the declaration
// itself, whatever the values). main is added (upstream has none)
// and checks foo returns 1.
fn foo(c_re: f32, c_im: f32) -> i32 {
    var sink: f32 = c_re + c_im;
    if (sink == 0.0) { return 1; }
    return 1;
}
fn main() -> i32 {
    if (foo(1.0, 2.0) != 1) { return 1; }
    if (foo(0.0, 0.0) != 1) { return 1; }
    return 0;
}
