// dump: sir
// q: Q79 Q126
// `defer (e)` runs behind the Err-tag test on each return edge, and a plain
// defer runs before it in reverse registration order.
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
