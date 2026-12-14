// source: refs/rust/src/llvm-project/clang/test/Sema/avr-interript-signal-attr.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `test_var` kept mutable
// c-note: upstream checks AVR interrupt/signal attribute placement:
// the attribute on a struct variable (expected-warning), with an argument
// (expected-error), on a non-void-returning function and on a function
// with parameters (expected-warnings) are all diagnosed; fooe..fooh are
// clean. SafeC has no interrupt/signal attributes, so they are dropped
// and every function is kept well formed with its C signature (foo's
// expected-error argument becomes a plain void function, fooa/fooc keep
// their int return, foob/food keep their int parameter); the struct
// variable becomes a plain global of a named struct. main is added
// (C test has none).
struct a {
    b: i32
}

var test_var: a = a { b: 0 };

fn foo() -> void {
}

fn fooa() -> i32 {
    return 0;
}

fn foob(x: i32) -> void {
}

fn fooc() -> i32 {
    return 0;
}

fn food(x: i32) -> void {
}

fn fooe() -> void {
}

fn foof() -> void {
}

fn foog() -> void {
}

fn fooh() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo();
    if (fooa() != 0) { bad += 1; }
    foob(0);
    if (fooc() != 0) { bad += 1; }
    food(0);
    fooe();
    foof();
    foog();
    fooh();
    unsafe { if (test_var.b != 0) { bad += 1;  }}
    return bad;
}
