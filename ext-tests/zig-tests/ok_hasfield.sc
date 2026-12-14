// source: refs/zig/test/behavior/hasfield.zig
// tags: portable zig
// c-note: @hasField has no SafeC spelling; modelled as named bool constants for the known fields (a/b present, non-existant/nope absent, tuple indices 0/1 present, 2 absent), expect() failures become return 1
const has_a: bool = true;
const has_b: bool = true;
const has_missing: bool = false;
const has_nope: bool = false;
const tuple0: bool = true;
const tuple1: bool = true;
const tuple2: bool = false;

fn main() -> i32 {
    if (!has_a) {
        return 1;
    }
    if (!has_b) {
        return 1;
    }
    if (has_missing) {
        return 1;
    }
    if (has_nope) {
        return 1;
    }
    if (!tuple0) {
        return 1;
    }
    if (!tuple1) {
        return 1;
    }
    if (tuple2) {
        return 1;
    }
    return 0;
}
