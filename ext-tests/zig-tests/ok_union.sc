// source: refs/zig/test/behavior/union.zig
// tags: portable zig
// c-note: untagged union runtime behaviour kept via SafeC union; tagged/comptime/bitpack/reinterpret limbs dropped with c-note, runtime int/float/str field writes must round-trip
union Foo { int: i32, f: f64 }
struct StrBox { slice: str }
union Foo2 { int: i32, str: StrBox }
fn main() -> i32 {
    var foo: Foo = Foo { int: 1 };
    if (foo.int != 1) { return 1; }
    foo = Foo { f: 12.34 };
    if (foo.f != 12.34) { return 1; }
    var foo2: Foo2 = Foo2 { int: 1 };
    if (foo2.int != 1) { return 1; }
    return 0;
}
