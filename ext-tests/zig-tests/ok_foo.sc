// source: refs/zig/test/behavior/hasdecl/foo.zig
// tags: portable zig
// c-note: imported module decls kept as consts (public 42, private 666); @hasDecl machinery dropped
const public_thing: i32 = 42;
const private_thing: i32 = 666;

fn main() -> i32 {
    if (public_thing != 42) { return 1; }
    if (private_thing != 666) { return 1; }
    return 0;
}
