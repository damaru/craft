// source: refs/zig/test/behavior/duplicated_test_names.zig
// tags: portable zig
// c-note: duplicated test names in different namespaces modelled as plain calls in main; empty tests dropped, thingy check kept
fn thingy(a: usize, b: usize) -> usize {
    return a + b;
}

fn main() -> i32 {
    var one: usize = 1;
    var two: usize = 2;
    var three: usize = 3;
    if (thingy(one, two) != three) {
        return 1;
    }
    return 0;
}
