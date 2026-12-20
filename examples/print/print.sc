// print.sc: a print macro as a compile-time function (spec 3.5, Q48) — fully safe edition.
//
// `print(x)` is a compile-time function. It takes its argument as a token, so a run-time
// name such as `total` stays a name in the generated code.
//
// The original edition routed the output through a host-provided foreign function
// (`print_i32`), which spec §13.3 makes necessarily unsafe. This edition expands to
// calls on the safe stdlib instead (`text.String.format` + `io.println`), so the unit
// contains no `unsafe` at all.
//
// The original edition also demonstrated unsafe hygiene (Q58): the caller's `$x`
// expression kept the caller's safety context inside the macro's `unsafe` block.
// That demonstration needs a foreign call and is gone here; the quote/splice mechanics
// are unchanged.

use io = include(std/io.sc);
use text = include(std/str.sc);

comptime fn print(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            const s: text.String = text.String.format(&v);
            io.println(s.as_str());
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