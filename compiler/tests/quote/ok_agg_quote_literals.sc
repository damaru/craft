// mode: run
// exit: 36
// A compile-time aggregate literal inside a quote: the evaluator builds the
// array, tuple and struct values and ct_materialise turns them back into HIR.
// q: Q44 Q108 Q168
struct P { x: i32, y: i32 }

comptime fn mk_arr() -> token { return quote { [10, 20, 30] }; }
comptime fn mk_tup() -> token { return quote { (1, 2) }; }
comptime fn mk_p() -> token { return quote { P { x: 4 } }; }

fn main() -> i32 {
    const a: [3]i32 = mk_arr();
    const t: (i32, i32) = mk_tup();
    const p: P = mk_p();
    const sum: i32 = a[2] + t.1 + p.x + p.y;
    return sum;
}
