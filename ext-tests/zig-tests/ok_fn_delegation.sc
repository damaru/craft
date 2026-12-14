// source: refs/zig/test/behavior/fn_delegation.zig
// tags: portable zig
// c-note: delegated fns (one/two/three/four) inlined as plain functions taking the field value; comptime custom-factory dropped to same arithmetic
struct Foo {
    a: u64
}

fn one(v: u64) -> u64 {
    return v + 1;
}

fn two(v: u64) -> u64 {
    return v + 2;
}

fn three(v: u64) -> u64 {
    return v + 3;
}

fn four(v: u64) -> u64 {
    return v + 4;
}

fn main() -> i32 {
    var foo: Foo = Foo { a: 10 };
    if (one(foo.a) != 11) { return 1; }
    if (two(foo.a) != 12) { return 1; }
    if (three(foo.a) != 13) { return 1; }
    if (four(foo.a) != 14) { return 1; }
    return 0;
}
