// mode: proof
// flags: --require=proved
// expect: E514 line 12
// q: Q91
fn need_pos(x: i32) -> i32
    requires(x > 0)
{
    return x;
}

fn caller_bad(x: i32) -> i32 {
    return need_pos(x);
}
