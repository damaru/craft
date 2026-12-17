// dump: drops
// q: Q79 Q126
// `defer (e)` runs on return edges behind the Err tag test, and a plain defer
// runs before it in reverse registration order; owner locals inside each copy
// are dropped on their edge.
fn fallible(n: i32) -> Result(i32, u8) {
    if n < 0 {
        return Result.Err(1);
    }
    return Result.Ok(n);
}

fn with_err_defer(n: i32) -> Result(i32, u8) {
    const p: own(i32) = box(n);
    defer {
        const plain: own(i32) = box(2);
    }
    defer (e) {
        const on_err: own(i32) = box(3);
    }
    if n > 0 {
        return Result.Ok(*p);
    }
    const v: i32 = fallible(n)?;
    return Result.Ok(v);
}

fn main() -> i32 {
    const r: Result(i32, u8) = with_err_defer(1);
    match r {
        Result.Ok(v) => { return v; }
        Result.Err(e) => { return 0; }
    }
}
