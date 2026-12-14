// source: refs/rust/src/llvm-project/clang/test/Sema/attr-callback.c
// tags: sema attributes
// review: fixed restored the missing args_3c declaration and added main so the file links
// c-note: expected-no-diagnostics upstream. Every function carries a
// __attribute__((callback(...))) naming which parameter is the callback (by
// index, by name, -1 for none, __ for no argument) plus the callback's
// arguments. SafeC has no attributes, so the functions are plain fns with the
// same typed parameters (fn-pointer parameters included) and empty bodies;
// the callback metadata is dropped. All nine upstream declarations are kept
// (args_3c was missing). main is added for run mode; the C test has none
// (-fsyntax-only), and it passes a real function for each callback parameter
// so the pointer-to-function shape is exercised.
fn no_args(callback: () -> void) -> void {
}

fn args_1(callback: (i32, f64) -> void, a: i32, b: f64) -> void {
}

fn args_2(a: i32, callback: (f64, f64) -> void, b: f64) -> void {
}

fn args_3(a: i32, callback: (f64, f64) -> void, b: f64) -> void {
}

fn no_argsb(callback: () -> void) -> void {
}

fn args_1b(callback: (i32, f64) -> void, a: i32, b: f64) -> void {
}

fn args_2b(a: i32, callback: (f64, f64) -> void, b: f64) -> void {
}

fn args_3b(a: i32, callback: (f64, f64) -> void, b: f64) -> void {
}

fn args_3c(a: i32, callback: (f64, f64) -> void, b: f64) -> void {
}

fn cb_void() -> void { }

fn cb_if(x: i32, y: f64) -> void { }

fn cb_ff(x: f64, y: f64) -> void { }

fn main() -> i32 {
    no_args(cb_void);
    args_1(cb_if, 1, 2.0);
    args_2(1, cb_ff, 2.0);
    args_3(1, cb_ff, 2.0);
    no_argsb(cb_void);
    args_1b(cb_if, 1, 2.0);
    args_2b(1, cb_ff, 2.0);
    args_3b(1, cb_ff, 2.0);
    args_3c(1, cb_ff, 2.0);
    return 0;
}
