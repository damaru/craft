// dump: sir
// q: Q126 Q140
// `?` early exit with a live owner local: the Err arm returns and drops the
// owner before TM_RETURN.
fn get(n: i32) -> Result(i32, u8) {
    if n < 0 {
        return Result.Err(1);
    }
    return Result.Ok(n);
}

fn try_chain(n: i32) -> Result(i32, u8) {
    const p: own(i32) = box(n);
    const v: i32 = get(n)?;
    const q: own(i32) = box(v + 1);
    return Result.Ok(*p + *q);
}
