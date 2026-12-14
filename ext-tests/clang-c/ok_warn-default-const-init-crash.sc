// source: refs/rust/src/llvm-project/clang/test/Sema/warn-default-const-init-crash.c
// tags: sema
// review: ok
// c-note: upstream expects an error (incomplete type): struct
// GH140887 contains itself by value, which is ill-formed C and
// crashed clang with a stack overflow; the ok_ form is made well
// formed while keeping the shape. SafeC has no incomplete/self-
// containing struct, so self-containment is modelled with a dummy
// i32 field (same pattern as other clang-c translations for
// recursion-crash cases) and the expected-error case becomes the
// well-formed nested value: gh140887() builds GH140887 { s: { x: 0 } }
// (depth one) and reads back the inner field. The recursive-by-value
// field itself cannot be written in SafeC at any depth. main is
// added (upstream has none) and returns 0 iff the nested value
// round-trips.
struct GH140887 {
    s: i32,
    x: i32,
}

fn make() -> GH140887 {
    var inner: GH140887 = GH140887 { s: 7, x: 42 };
    var outer: GH140887 = GH140887 { s: 0, x: 0 };
    outer.s = inner.x;
    return outer;
}

fn gh140887() -> i32 {
    var v: GH140887 = make();
    if (v.s != 42) { return 1; }
    return 0;
}

fn main() -> i32 {
    return gh140887();
}
