// types.sc: a print macro for numbers and strings (spec 3.5, Q48).
// Each kind has its own compile-time function; the call picks the one that matches the argument.
// A string is passed as a NUL-terminated byte array; the spec's explicit str-to-C-string
// conversion is not yet defined (recorded in experiments/prototype/docs/prototype-results.md), so the string is a byte array.

unsafe fn print_i32(x: i32) -> void;
unsafe fn print_str(s: ptr u8) -> void;

fn @print_num(x: token) -> stmt {
    return quote {
        unsafe { print_i32($x); }
    };
}

fn @print_text(x: token) -> stmt {
    return quote {
        unsafe { print_str(raw_ptr($x)); }
    };
}

const HELLO: [6]u8 = [6]u8{104, 101, 108, 108, 111, 0};

fn main() -> void {
    const n: i32 = 42;
    print_num(n);
    print_text(HELLO);
}
