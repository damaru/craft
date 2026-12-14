// source: refs/rust/src/llvm-project/clang/test/Sema/align_value.c
// tags: sema
// review: ok
// c-note: upstream is a -verify test over the align_value attribute: the
// well-formed typedefs and parameters carry it, and the malformed forms (63,
// -2, wrong argument count, non-integer, non-pointer) are expected errors or
// warnings. SafeC has no attributes, so every attribute is dropped and the
// malformed declarations become ordinary aliases; the pointer aliases stay
// pointer types (checked and lowered for parameters) and the non-pointer alias
// `aligned_int` is i32. main is added for the run-mode area.
type aligned_double = ptr f64;
type aligned_double1 = ptr f64;
type aligned_double2 = ptr f64;
type aligned_double3 = ptr f64;
type aligned_double3a = ptr f64;
type aligned_double3b = ptr f64;
type aligned_double4 = ptr f64;
type aligned_int = i32;
type aligned_double5 = ptr f64;

fn foo(x: aligned_double, y: ptr f64) -> void { }

fn bar() -> void { }

fn main() -> i32 {
    return 0;
}
