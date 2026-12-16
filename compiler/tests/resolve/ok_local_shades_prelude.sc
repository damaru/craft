// ISS-685 (SI-016): a local, parameter or pattern binder may shadow a
// prelude name; the binder wins by ordinary scope lookup.
fn f(sleep: u64) -> u64 { const replace: u64 = sleep * 2; return replace; }
fn g() -> i32 {
    const min: i32 = 1;
    var len: i32 = 2;
    const s: str = "hi";
    return min + len;
}
fn h(box: i32) -> i32 { return box; }
fn hs(str: i32) -> i32 { return str; }
fn unwrap(o: Option(i32)) -> i32 { return match o { Some(free) => free, None => 0 }; }
fn total(xs: [3]i32) -> i32 {
    var acc: i32 = 0;
    for swap in xs { acc = acc + swap; }
    return acc;
}
