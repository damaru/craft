unsafe fn print_i32(x: i32) -> void;

comptime fn log_int(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            unsafe { print_i32(v); }
        }
    };
}

fn main() -> i32 {
    const base: i32 = 40;
    log_int(base + 2);
    return 0;
}