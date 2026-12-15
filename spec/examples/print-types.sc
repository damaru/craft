// print-types.sc: one print macro per kind of value (spec 3.5, Q48).
//
// Each kind has its own compile-time function; the call site picks the one that matches the
// argument. Both foreign functions are provided by the program's host (the test runtime is
// experiments/prototype/tests/m4/rt.c).
//
// C strings (spec 4.4, memory.md 4a, Q129): a string literal becomes a C string with
// text.cstr (std/str), which needs no allocation and rejects an interior NUL at compile time (Q161).
// CStr.as_ptr lends the ptr const c_char that the foreign function takes.
//
// Unsafe hygiene (spec 3.5, Q58): each quote binds the caller's expression `$x` to a hygienic
// local outside its `unsafe` block, so the caller's expression keeps the caller's safety context.

use text = include(std/str.sc);

unsafe fn print_i32(x: i32) -> void;
unsafe fn print_str(s: ptr const c_char) -> void;

comptime fn print_num(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            unsafe { print_i32(v); }
        }
    };
}

comptime fn print_text(x: token) -> stmt {
    return quote {
        {
            const s = $x;
            unsafe { print_str(s.as_ptr()); }
        }
    };
}

fn main() -> void {
    const n: i32 = 42;
    const hello = text.cstr("hello");
    print_num(n);
    print_text(hello);
}
