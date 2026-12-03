// match: integer arms, negative and hex arms, default, optional commas
fn classify(x: i32) -> i32 {
    var r: i32 = 0;
    match x {
        0 => { r = 10; }
        -1 => { r = 20; },
        0x10 => { r = 30; }
        default => { r = 40; }
    }
    match r {
        default => { return r; }
    }
    return r;
}
