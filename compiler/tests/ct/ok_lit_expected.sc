// An integer literal in compile-time code takes the primitive type the
// position expects (CT-H4).  Every literal used to be i32, so
// `const D: i64 = 2147483647 + 1` reported -2147483648 and
// `const B: u8 = 200 + 100` carried 300 instead of wrapping in u8.
// The expectation comes from the declaration (`const`/`var`), from a `return`
// value, and from a `comptime fn` body's tail; with none, the literal stays i32, which
// is what the checker's own literal typing does.
use m = include("../../std/meta.sc");

const B: u8 = 200 + 100;
const C: u64 = 4000000000 + 1;
const D: i64 = 2147483647 + 1;
const E: i32 = 10 + 20;
const NEG: i8 = -100 - 28;

comptime fn ret_i64() -> i64 {
    return 2147483647 + 1;
}

comptime fn tail_i64() -> i64 {
    2147483647 + 1
}

comptime fn local_u64() -> u64 {
    const k: u64 = 4000000000 * 2;
    return k;
}

comptime fn narrow_u8() -> u8 {
    const x: u8 = 200 + 100;
    return x;
}

m.assert(B == 44, "const B: u8 wraps in u8");
m.assert(C == 4000000001, "const C: u64 keeps 4e9");
m.assert(D == 2147483648, "const D: i64 does not wrap at i32");
m.assert(E == 30, "const E: i32");
m.assert(NEG == -128, "const NEG: i8");
m.assert(ret_i64() == 2147483648, "a return value is read with the result type");
m.assert(tail_i64() == 2147483648, "a body tail is read with the result type");
m.assert(local_u64() == 8000000000, "a body const is read with its declared type");
m.assert(narrow_u8() == 44, "a body const u8 wraps in u8");

fn main() -> i32 {
    return 0;
}
