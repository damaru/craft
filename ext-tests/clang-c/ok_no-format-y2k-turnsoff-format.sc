// source: refs/rust/src/llvm-project/clang/test/Sema/no-format-y2k-turnsoff-format.c
// tags: sema
// review: ok
// c-note: upstream expects a format-type warning for passing an unsigned int
// where the format attribute declares a char*. SafeC has no format
// attributes, and a str argument has no length conversion, so foo takes an
// i32 descriptor (the C passes a: c_uint) and drops the format string; bar
// keeps its c_uint parameter. main is added for run mode (C has none).
fn foo(a: i32) -> void {
}

fn bar(a: c_uint) -> void {
    var z: c_uint = 0;
    if (a != z) {
        foo(0);
    }
}

fn main() -> i32 {
    var a: c_uint = 0;
    bar(a);
    return 0;
}
