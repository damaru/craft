// q: Q74
// Opaque extern "C" types inside array types and generic instantiations:
// their composite C type names must be valid identifiers, not embed
// "struct NAME" with a space.
extern "C" {
    type Foo;
    type Bar;
}

struct Holder { pub xs: [3]ptr Foo }

fn make() -> Holder {
    var h: Holder;
    var p: ptr Foo = null;
    var i: usize = 0;
    while i < 3 { h.xs[i] = p; i = i + 1; }
    return h;
}

fn pair() -> Result((ptr Foo, ptr Bar), i32) {
    var a: ptr Foo = null;
    var b: ptr Bar = null;
    return Ok((a, b));
}

fn main() -> i32 {
    const h = make();
    const _ = h;
    const _ = pair();
    return 0;
}
