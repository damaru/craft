// print.sc: a print macro as a compile-time function (spec 3.5, Q48).
//
// `print(x)` is a compile-time function. It takes its argument as a token, so a run-time
// name such as `total` stays a name in the generated code. Each call expands to one call of
// the foreign function print_i32, which the program's host provides.
//
// Unsafe hygiene (spec 3.5, Q58): the `unsafe` block below covers only the tokens this quote
// wrote. The caller's expression `$x` keeps the caller's safety context, so `print(*p)` with a
// raw pointer `p` is still an error unless the call itself is inside `unsafe`. The value is
// bound to a hygienic local first, so the spliced expression is outside the `unsafe` block.
//
// Build: safec --emit-c examples/print.sc out.c; then link out.c with a file that defines
// print_i32 (the test runtime is experiments/prototype/tests/m4/rt.c).

unsafe fn print_i32(x: i32) -> void;

comptime fn print(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            unsafe { print_i32(v); }
        }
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
