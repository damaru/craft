// g_print_types.sc -- one print macro per kind of value (spec 3.5, Q48).
//
// Port of experiments/prototype/tests/m4/ok_print_types.sc, in the
// spec/examples/print-types.sc syntax (M2e e31): a string becomes a C string
// with text.cstr of std/str and CStr.as_ptr lends the ptr const c_char.
//
// xfail: text.cstr is an imported `fn @`; expanding a compile-time function
//        from another unit is not implemented yet (M2e e35), so the call
//        reports E601 "compile-time function 'cstr' has no implementation".
// flags: -I tests/lib -I compiler/tests/lib
// run: 42
// run: hello
// q: Q48 Q58 Q161

use text = include(std/str.sc);

unsafe fn print_i32(x: i32) -> void;
unsafe fn print_str(s: ptr const c_char) -> void;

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
            print_str(s.as_ptr());
        }
    };
}

fn main() -> void {
    const n: i32 = 42;
    const hello = text.cstr("hello");
    print_num(n);
    print_text(hello);
}
