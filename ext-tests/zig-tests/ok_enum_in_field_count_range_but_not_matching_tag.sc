// source: refs/zig/test/errors/enum_in_field_count_range_but_not_matching_tag
// tags: portable zig
// c-note: enumFromInt(0) with no matching tag (tags 10,11) kept as tag-membership check with explicit values
enum Foo {
    A = 10,
    B = 11
}

fn entry() -> void {
    var v: i32 = 0;
    var found: i32 = 0;
    if (v == 10) { found = 1; }
    if (v == 11) { found = 1; }
    if (found == 0) {
        v = 1;
    }
}
