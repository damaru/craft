// source: refs/zig/test/behavior/extern.zig
// tags: portable zig
// c-note: @extern/@export symbol checks kept as direct calls/values: mystery symbol 1234, mystery fn 4567, another 12345; weak/strong export alias tests dropped
var a_mystery_symbol: i32 = 1234;

fn a_mystery_function() -> i32 {
    return 4567;
}

fn another_mystery_function() -> u32 {
    return 12345;
}

fn an_extern_function() -> void {
}

fn main() -> i32 {
    if (a_mystery_symbol != 1234) { return 1; }
    if (a_mystery_function() != 4567) { return 1; }
    if (another_mystery_function() != 12345) { return 1; }
    an_extern_function();
    return 0;
}
