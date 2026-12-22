// source: refs/zig/test/behavior/struct.zig
// tags: portable zig
// c-note: struct field behaviour modelled with named struct and explicit field checks
struct Foo {
    a: i32,
    b: i32
}
fn main() -> i32 {
    var s: Foo = Foo { a: 1234, b: 0 };
    s.a += 1;
    if (s.a != 1235) { return 1; }
    return 0;
}
