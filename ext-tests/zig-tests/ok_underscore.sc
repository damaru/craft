// source: refs/zig/test/behavior/underscore.zig
// tags: portable zig
// c-note: underscore discard modelled by plain expression statements; optionalReturnError always returns error so while captures never execute body
fn optional_return_error() -> i32 {
    return 1;
}
fn main() -> i32 {
    var ignored: i32 = 0;
    if (ignored == 1) { return 1; }
    var e: i32 = optional_return_error();
    if (e != 1) { return 1; }
    return 0;
}
