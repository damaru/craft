// mode: run
// exit: 0
// q: Q78 Q126

fn check_ok(r: Result(i32, i32)) -> i32 {
    match r.ok() {
        Option.Some(v) => { return v; }
        Option.None => { return -1; }
    }
}

fn check_ok_or(o: Option(i32)) -> i32 {
    match o.ok_or(99) {
        Result.Ok(v) => { return v; }
        Result.Err(e) => { return e; }
    }
}

fn main() -> i32 {
    const r1: Result(i32, i32) = Ok(42);
    const r2: Result(i32, i32) = Err(7);
    if check_ok(r1) != 42 { return 1; }
    if check_ok(r2) != -1 { return 2; }

    const o1: Option(i32) = Some(13);
    const o2: Option(i32) = None;
    if check_ok_or(o1) != 13 { return 3; }
    if check_ok_or(o2) != 99 { return 4; }

    // Long string literal (>128 bytes) to exercise const_expr CV_STR formatting.
    const long_s: str = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    if long_s.len != 144 { return 5; }
    return 0;
}
