// mode: run
// exit: 40
// q: Q44
// A tuple read by field inside a `comptime fn` body.  The HIR keeps `t.1` as
// HX_MEMBER with no name and the field number in .op, so the evaluator must
// read the tuple element from CV_TUPLE; before ISS-144 item 3 it reported
// "member '' has no compile-time value" while `t[1]` already worked.
comptime fn second(t: (i32, i32)) -> token {
    const v: i32 = t.1;
    return quote { $v };
}
comptime fn second_by_index(t: (i32, i32)) -> token {
    const v: i32 = t[1];
    return quote { $v };
}
fn main() -> i32 {
    const by_field: i32 = second((10, 20));
    const by_index: i32 = second_by_index((10, 20));
    return by_field + by_index;
}
