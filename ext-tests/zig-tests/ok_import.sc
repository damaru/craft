// source: refs/zig/test/behavior/import.zig
// tags: portable zig
// c-note: @import has no SafeC spelling; imported namespace foo modelled as a plain function returning 1234, same-import identity and empty import dropped, expect() failures become return 1
fn foo() -> i32 {
    return 1234;
}

fn main() -> i32 {
    var e: i32 = 1234;
    if (foo() != e) {
        return 1;
    }
    return 0;
}
