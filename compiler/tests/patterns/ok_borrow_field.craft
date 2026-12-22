// q: Q29 Q124
// The exhaustiveness matrix splits a borrow-typed column into its pointee, the
// same peel the pattern checker applies, so a literal sub-pattern on a `ref`
// field matches the field's value instead of nothing: without the peel the
// second arm below was reported unreachable.
enum Opt { None, Some(i32) }
struct S { r: ref(_, i32), b: bool }
struct V { o: ref(_, Opt), n: i32 }

fn literal_field(s: S) -> i32 {
    return match s {
        S { r: 0, b: _ } => 1,
        S { r: _, b: _ } => 0,
    };
}

fn nested_variant(v: V) -> i32 {
    return match v {
        V { o: Opt.Some(1), n: _ } => 1,
        V { o: _, n: _ } => 0,
    };
}
