// g_print.sc -- a print macro as a compile-time function (spec 3.5).
//
// Port of experiments/prototype/tests/m4/ok_print.sc (M2e e31). `print(x)`
// expands at compile time to a call of the foreign print_i32; the argument is
// a token, so a run-time name stays a name in the expansion. The quote is a
// block expression because a bare statement quote has no call position yet.
//
// run: 42
// run: 7
// q: Q48 Q58 Q110 Q113

unsafe fn print_i32(x: i32) -> void;

comptime fn print(x: token) -> token {
    return quote {
        {
            const v: i32 = $x;
            print_i32(v);
        }
    };
}

fn main() -> void {
    const a: i32 = 40 + 2;
    unsafe {
        print(a);
        print(7);
    }
}
