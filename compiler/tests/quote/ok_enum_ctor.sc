// mode: run
// exit: 4
// q: Q126 Q200
// Enum construction in compile-time code (ISS-144 item 4).
//
// Two routes, both exercised here.  `quote { Shape.Circle(3) }` returns the
// construction as syntax, which the caller materialises back into a run-time
// HK_VARIANT.  `Shape.Circle(3)` written as a value inside a `comptime fn` body is
// evaluated: the evaluator builds a CV_ENUM over the enum declaration with
// the variant index and the payload values, the same shape ct_materialise
// (for a payloadless variant) and interp_pat.c's HP_VARIANT case read.
// Before ISS-144 item 4 that second route reported "call has no
// compile-time value" (E511).
enum Shape { Circle(i32), Square(i32), Empty }

comptime fn mk_circle() -> token { return quote { Shape.Circle(3) }; }
comptime fn circle() -> Shape { return Shape.Circle(3); }

// A compile-time Shape value built by `circle()`, read in compile-time code.
// The const lives inside the `comptime fn`: a payload CV_ENUM still has no
// expression form to seed a run-time const (mat_enum refuses a payload
// variant, as it already does for CV_TUPLE and CV_STRUCT).
comptime fn is_three() -> i32 {
    const s: Shape = circle();
    if (s == Shape.Circle(3)) { return 1; }
    return 0;
}

fn main() -> i32 {
    const quoted: Shape = mk_circle();
    match (quoted) {
        Shape.Circle(c) => { return c + is_three(); }
        Shape.Square(q) => { return q; }
        Shape.Empty => { return 0; }
    }
}
