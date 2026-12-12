// g_print_types.sc -- one print macro per kind of value (spec 3.5, Q48).
//
// Port of experiments/prototype/tests/m4/ok_print_types.sc, in the
// spec/examples/print-types.sc syntax (M2e e31): a string becomes a `CStr`
// with text.cstr of std/str and is handed to the foreign printer.
//
// The point of the file is a macro of ANOTHER unit: `text.cstr` writes the
// private field `s` of its own unit's `CStr` inside a quote (Q152), so that
// field access belongs to std/str, not to this unit (E204 before hygiene
// named the definition site).  There are no `// run:` lines: the quote area
// is check-only, and the C string this program would print is the
// compiler-provided `cstr` intrinsic of M3e, which is not implemented yet
// (the stub in tests/lib/std/str.sc says so).
//
// flags: -I tests/lib -I compiler/tests/lib
// q: Q48 Q58 Q161

use text = include(std/str.sc);

unsafe fn print_i32(x: i32) -> void;
unsafe fn print_str(s: text.CStr) -> void;

fn @print_num(x: token) -> token {
    return quote {
        {
            const v: i32 = $x;
            print_i32(v);
        }
    };
}

fn @print_text(x: token) -> token {
    return quote {
        {
            const s = $x;
            print_str(s);
        }
    };
}

fn main() -> void {
    const n: i32 = 42;
    const hello = text.cstr("hello");
    print_num(n);
    print_text(hello);
}
