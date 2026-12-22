// dump: drops
// q: Q41 Q126
// `?` early exit with live owners in two scopes drops the inner owner before
// the outer one on the Err return edge.
fn get(n: i32) -> Result(i32, u8) {
    if n < 0 {
        return Result.Err(1);
    }
    return Result.Ok(n);
}

fn f(n: i32) -> Result(i32, u8) {
    const outer: own(i32) = box(n);
    {
        const inner: own(i32) = box(n + 1);
        const v: i32 = get(n)?;
        return Result.Ok(*outer + *inner + v);
    }
}

fn main() -> i32 {
    const r: Result(i32, u8) = f(-1);
    match r {
        Result.Ok(v) => { return v; }
        Result.Err(e) => { return 0; }
    }
}
