// source: refs/zig/test/behavior/decltest.zig
// tags: portable zig
// c-note: decl-named test modelled as call in main; unreachable on mismatch becomes return 1
fn the_add_function(a: c_uint, b: c_uint) -> c_uint {
    return a + b;
}

fn main() -> i32 {
    var one: c_uint = 1;
    var two: c_uint = 2;
    var three: c_uint = 3;
    if (the_add_function(one, two) != three) {
        return 1;
    }
    return 0;
}
