// q: Q155 Q161
// Top-level `const` lowers to `static const` and a top-level `var` to a
// mutable `static`; a `const` struct literal of constant fields lowers to a
// C static with a designated initializer.  (The emitted forms are checked
// directly with `build --emit-c`; this fixture exercises their values.)
const LIMIT: i32 = 4;
const FLAG: bool = true;
var count: i32 = 2;
struct Opts { fast: bool, n: i32 }
const OPTS: Opts = Opts { fast: true, n: 3 };

fn main() -> i32 {
    if LIMIT != 4 { return 1; }
    if !FLAG { return 2; }
    if OPTS.n != 3 { return 3; }
    if !OPTS.fast { return 4; }
    unsafe {
        count = count + 1;
        if count != 3 { return 5; }
    }
    return 0;
}
