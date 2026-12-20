// mode: run
// Variant patterns in compile-time code (HP_VARIANT).  The variant hook
// compared the pattern's def -- a DK_VARIANT -- with the value's `agg.def`,
// which is the parent ENUM declaration, so the two could never be equal and
// every variant pattern mismatched:
//
//   enum E { A, B }
//   comptime fn f(x: E) -> i32 { var E.A = x; return 1; }
//   const V: i32 = f(E.A);            // E601: variant pattern does not match
//
// A pattern now matches a value whose parent enum is the variant's parent and
// whose variant index is that variant's declaration index; payload patterns
// then bind the payload values in declaration order.
use m = include("../../std/meta.sc");

enum E {
    A,
    B(i32),
    C
}

enum Shape {
    Dot,
    Line(i32, i32)
}

comptime fn unit_variant(x: E) -> i32 {
    var E.A = x;
    return 1;
}

comptime fn last_variant(x: E) -> i32 {
    var E.C = x;
    return 3;
}

comptime fn payload(x: E) -> i32 {
    var E.B(n) = x;
    return n;
}

comptime fn two_field_payload(s: Shape) -> i32 {
    var Shape.Line(w, h) = s;
    return w * h;
}

comptime fn tuple_pattern() -> i32 {
    var (a, b): (i32, i32) = (4, 5);
    return a * 10 + b;
}

m.assert(unit_variant(E.A) == 1, "a unit variant pattern matches its own variant");
m.assert(last_variant(E.C) == 3, "the last variant of an enum");
m.assert(payload(E.B(7)) == 7, "a one-field payload binds its value");
m.assert(two_field_payload(Shape.Line(3, 4)) == 12, "a two-field payload");
m.assert(tuple_pattern() == 45, "a tuple pattern still binds both fields");

fn main() -> i32 {
    return 0;
}
