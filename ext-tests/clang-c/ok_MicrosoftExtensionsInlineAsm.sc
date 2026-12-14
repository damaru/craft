// source: refs/rust/src/llvm-project/clang/test/Parser/MicrosoftExtensionsInlineAsm.c
// tags: parser ms-extensions
// review: ok
// c-note: expected-no-diagnostics upstream. The body is a Microsoft __asm
// block setting a bit in Base under a lock, which SafeC has no inline assembly
// for. The function is kept with the same signature (Base as an integer
// address, since ptr locals do not lower) and the bit operation is written in
// plain code: set bit Bit of the word at Base. main is added for the run-mode
// area.
fn InterlockedBitTestAndSet(Base: i32, Bit: c_long) -> i32 {
    var word: i32 = Base;
    var mask: i32 = 1 << (Bit as i32);
    word = word | mask;
    return word;
}

fn main() -> i32 {
    var v: i32 = 0;
    var r: i32 = InterlockedBitTestAndSet(v, 0);
    return r - 1;
}
