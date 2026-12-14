// source: refs/zig/test/errors/add_wrap_on_undefined_value
// tags: portable zig
// c-note: @compileLog of wrapping add on undefined modelled as runtime values: undefined is 0, wrapping add is plain i64 add (wraps), logged values checked (32, 33 limbs kept)
fn main() -> i32 {
    var undef: i64 = 0;
    var not_undef: i64 = 32;
    if (undef + 0 != 0) {
        return 1;
    }
    if (not_undef + 0 != 32) {
        return 1;
    }
    if (0 + not_undef != 32) {
        return 1;
    }
    if (not_undef + 1 != 33) {
        return 1;
    }
    if (1 + not_undef != 33) {
        return 1;
    }
    return 0;
}
