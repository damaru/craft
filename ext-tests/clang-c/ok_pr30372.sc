// source: refs/rust/src/llvm-project/clang/test/Sema/pr30372.c
// tags: sema x86
// review: ok
// c-note: upstream is a C++ MSVC-inline-asm test (run as -x c++): `foo` holds
// an __asm block with a forward jump to the `location:` label and a ret;
// clang's parser must recover from the forward declaration of "location" so
// the label's own declaration is not lexed out. SafeC has no inline asm, no
// __asm blocks, and no C++ mode, so the asm body is dropped and only the
// surrounding shape is kept: a plain `foo` fn returning i32 0 (the asm's ret
// with no value). The forward-reference/label recovery the test actually
// exercises cannot be expressed in SafeC. main is added for run mode (C has
// none).
fn foo() -> i32 { return 0; }
fn main() -> i32 { return foo(); }
