// print-types.sc: one print macro per kind of value (spec 3.5, Q48) — fully safe edition.
//
// The original edition routed output through host-provided foreign functions
// (`print_i32`, `print_str`) and C strings (`text.cstr` + `as_ptr`), which spec
// §13.3 makes necessarily unsafe. This edition keeps the "one macro per kind"
// structure but routes both kinds through the safe stdlib: numbers via
// `text.String.format`, text directly — a string literal is already a `str`,
// so the CStr round-trip is not needed. No `unsafe` anywhere.

use io = include(std/io.sc);
use text = include(std/str.sc);

comptime fn print_num(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            const s: text.String = text.String.format(&v);
            io.println(s.as_str());
        }
    };
}

comptime fn print_text(x: token) -> stmt {
    return quote {
        {
            const s = $x;
            io.println(s);
        }
    };
}

fn main() -> void {
    const n: i32 = 42;
    print_num(n);
    print_text("hello");
}