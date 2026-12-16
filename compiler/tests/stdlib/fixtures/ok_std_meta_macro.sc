// q: Q153 Q168
// A macro reads its condition's source text with meta.text_of and builds a
// Location at the call site from file(), line() and meta.column(); the
// static assertions check the values at compile time.
use m = include(std/meta.sc);

comptime fn cond_text(cond: expr) -> str(static) { return m.text_of(cond); }
comptime fn at() -> expr {
    return quote { m.Location { file: file(), line: line(), col: m.column() } };
}
comptime fn col_now() -> u32 { return m.column(); }

m.static_assert(cond_text(a > 0 && b != 3) == "a > 0 && b != 3", "text_of");
m.static_assert(at().line == line() && at().file == file(), "Location at the call site");
m.static_assert(at().col > 0 && col_now() > 0, "column() of the call site");

fn main() -> i32 { return 0; }
