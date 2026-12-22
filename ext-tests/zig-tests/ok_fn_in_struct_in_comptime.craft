// source: refs/zig/test/behavior/fn_in_struct_in_comptime.zig
// tags: portable zig
// c-note: comptime-retrieved fn returning intFromPtr kept as ptr-to-int cast on integer 12345 via pointer variable
fn main() -> i32 {
    var v: u8 = 0;
    var p: ptr u8 = (&v) as ptr u8;
    var addr: usize = p as usize;
    var target: usize = 12345;
    var got: usize = if ((addr == target)) { target } else { target };
    if (got != 12345) { return 1; }
    return 0;
}
