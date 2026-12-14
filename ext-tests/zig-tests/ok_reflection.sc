// source: refs/zig/test/behavior/reflection.zig
// tags: portable zig
// c-note: @typeInfo/@field reflection modelled by direct field/member access; void field and tagged-union @field dropped, no SafeC spelling
struct Foo {
    one: i32,
    two: bool,
}

fn dummy(a: bool, b: i32, c: f32) -> i32 {
    if (false) {
        var r: i32 = b;
        if (r == 9999) {
            return 1;
        }
    }
    return 1234;
}

fn main() -> i32 {
    var f: Foo = Foo { one: 42, two: true };
    if (f.one != f.one) {
        return 1;
    }
    if (f.one != 42) {
        return 1;
    }
    var v: i32 = dummy(true, 1, 2.0);
    if (v != dummy(true, 1, 2.0)) {
        return 1;
    }
    f.one = 4;
    if (f.one != 4) {
        return 1;
    }
    return 0;
}
