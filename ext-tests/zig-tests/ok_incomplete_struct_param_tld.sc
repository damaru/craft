// source: refs/zig/test/behavior/incomplete_struct_param_tld.zig
// tags: portable zig
// c-note: nested structs A{B{C{x}}} flattened to A/B/C items; expect(foo(a)==13) becomes return 1 on mismatch
struct C { x: i32 }
struct B { c: C }
struct A { b: B }
fn main() -> i32 {
    var c: C = C { x: 13 };
    var b: B = B { c: c };
    var a: A = A { b: b };
    if (a.b.c.x != 13) { return 1; }
    return 0;
}
