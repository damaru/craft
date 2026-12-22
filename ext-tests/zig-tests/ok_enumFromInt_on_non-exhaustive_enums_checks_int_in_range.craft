// source: refs/zig/test/errors/enumFromInt_on_non-exhaustive_enums_checks_int_in_range
// tags: portable zig
// c-note: @compileLog out-of-range enumFromInt(100) for u3 kept as range check on the int before conversion
fn entry() -> void {
    var v: i32 = 100;
    var lim: i32 = 7;
    var bad: i32 = 0;
    if (v > lim) {
        bad = 1;
    }
    v = bad;
}
