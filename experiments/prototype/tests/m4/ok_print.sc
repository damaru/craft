// print_macro.sc: a print macro as a compile-time function (spec 3.5).
// `print(x)` expands at compile time to a call of the foreign print_i32.

unsafe fn print_i32(x: i32) -> void;

comptime fn print(x: token) -> stmt {
    return quote {
        unsafe { print_i32($x); }
    };
}

fn main() -> void {
    const a: i32 = 40 + 2;
    print(a);
    print(7);
}
