// source: refs/zig/test/behavior/undefined.zig
// tags: portable zig
// c-note: undefined locals modelled as zero-initialized vars; kept checks: array init [0]=1,[4]=2,[7]=3,[9]=4 and struct field writes 2 then 3
struct Foo {
    x: i32,
}
fn main() -> i32 {
    var arr: [10]i32 = [0, ..];
    arr[0] = 1;
    arr[4] = 2;
    arr[7] = 3;
    arr[9] = 4;
    if (arr[0] != 1) { return 1; }
    if (arr[4] != 2) { return 1; }
    if (arr[7] != 3) { return 1; }
    if (arr[9] != 4) { return 1; }
    var foo: Foo = Foo { x: 0 };
    foo.x = 2;
    if (foo.x != 2) { return 1; }
    foo.x = 3;
    if (foo.x != 3) { return 1; }
    return 0;
}
