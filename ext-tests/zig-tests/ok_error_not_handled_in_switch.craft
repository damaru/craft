// source: refs/zig/test/errors/error_not_handled_in_switch
// tags: portable zig
// c-note: error union modelled as i32 code; exhaustive switch over foo ranges kept with match, unhandled Bar/Baz arms added explicitly
fn foo(x: i32) -> i32 {
    var r: i32 = 0;
    match (x) {
        0..=10 => { r = 1; }
        11..=20 => { r = 2; }
        21..=30 => { r = 3; }
        default => { r = 0; }
    }
    return r;
}

fn entry() -> void {
    var e: i32 = foo(452);
    match (e) {
        1 => { }
        2 => { }
        3 => { }
        default => { }
    }
}
