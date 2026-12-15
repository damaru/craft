// ok_macro.sc: a compile-time function that returns an expr; a constant argument is spliced.
unsafe fn print_i32(x: i32) -> void;

comptime fn twice(x: expr) -> expr {
    return quote { $x + $x };
}

fn main() -> void {
    const v: i32 = twice(21);
    unsafe { print_i32(v); }
}
