// mode: proof
// flags: --require=proved-strict --judge
// q: Q91 Q95
fn need_pos(x: i32) -> i32
    requires(x > 0)
{
    return x;
}

fn caller_ok(x: i32) -> i32 {
    if (x > 0) {
        return need_pos(x);
    }
    return 0;
}
