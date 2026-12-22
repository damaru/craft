// source: refs/zig/test/behavior/switch_on_captured_error.zig
// tags: portable zig
// c-note: error union catch-switch modelled with i32 error codes (A=0,B=1,C=2) and is_err flag; value 3 passes through, error.A maps to 0
fn handle(is_err: i32, err: i32, val: c_ulonglong) -> c_ulonglong {
    if (is_err == 0) { return val; }
    match (err) {
        0 => { return 0; }
        1 => { return (err as c_ulonglong) + 4; }
        2 => { return (err as c_ulonglong) + 4; }
        default => { return 99; }
    }
}
fn main() -> i32 {
    if (handle(0, 0, 3) != 3) { return 1; }
    if (handle(1, 0, 3) != 0) { return 1; }
    return 0;
}
