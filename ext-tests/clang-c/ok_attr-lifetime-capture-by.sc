// source: refs/rust/src/llvm-project/clang/test/Sema/attr-lifetime-capture-by.c
// tags: sema c23
// review: ok
// c-note: upstream expects errors for every malformed use of the
// lifetime_capture_by attribute (on a function, and with a non-parameter,
// missing, string or self-referencing argument). SafeC has no such
// attribute, so all attributes are dropped and the declarations are kept
// in their well-formed shape. Pointers do not lower through the emitter
// yet (E600-slice), so every int* / struct S* parameter and the struct S
// field use i32 instead: capture and capture_gnu keep their three
// parameters, attr_on_function keeps its one parameter, and the five
// invalid_args parameters become plain i32 parameters whose stub body
// returns the first plus the rest. main is added for the run-mode area;
// the C test is -fsyntax-only and has no main.
struct S { x: i32 }

fn capture(x: i32, s: i32, t: i32) -> void {}

fn capture_gnu(x: i32, s: i32, t: i32) -> void {}

fn attr_on_function(x: i32) -> void {}

fn attr_on_function_gnu(x: i32) -> void {}

fn invalid_args(x1: i32, x2: i32, x3: i32, x4: i32, x5: i32) -> i32 {
    return x1 + x2 + x3 + x4 + x5;
}

fn invalid_args_gnu(x1: i32, x2: i32, x3: i32, x4: i32, x5: i32) -> i32 {
    return x1 + x2 + x3 + x4 + x5;
}

fn main() -> i32 {
    return invalid_args(1, 2, 3, 4, 5) + invalid_args_gnu(1, 2, 3, 4, 5) - 30;
}
