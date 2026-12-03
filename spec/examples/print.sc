// print.sc: a print macro as a compile-time function (spec 3.5, Q48).
//
// `print(x)` is a compile-time function. It takes its argument as a token, so a run-time
// name such as `total` stays a name in the generated code. Each call expands to one call of
// the foreign function print_i32, which the program's host provides.
//
// Build: safec --emit-c examples/print.sc out.c; then link out.c with a file that defines
// print_i32 (the test runtime is experiments/prototype/tests/m4/rt.c).

unsafe fn print_i32(x: i32) -> void;

fn @print(x: token) -> stmt {
    return quote {
        unsafe { print_i32($x); }
    };
}

fn main() -> void {
    const base: i32 = 40;
    var total: i32 = base + 2;
    print(total);
    print(7);
    total = total * 2;
    print(total);
}
