// source: refs/zig/test/behavior/switch_prong_implicit_cast.zig
// tags: portable zig
// c-note: tagged union switch modelled with tag i32 (One=0,Two=1) and bool payload as i32; foo(2) is Two=true so result is true
fn main() -> i32 {
    var id: c_ulonglong = 2;
    var tag: i32 = 0;
    var two_val: i32 = 0;
    if (id == 2) {
        tag = 1;
        two_val = 1;
    } else {
        if (id == 1) {
            tag = 0;
        } else {
            return 1;
        }
    }
    var result: i32 = 0;
    match (tag) {
        0 => { result = 0; }
        1 => { result = two_val; }
        default => { result = 0; }
    }
    if (result == 0) { return 1; }
    return 0;
}
