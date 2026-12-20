// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3341.c
// tags: conformance c2y
// review: ok
// c-note: upstream is expected-no-diagnostics (GNU warnings only):
// empty struct R, nested empty struct S { struct { }; }, struct T
// { int : 0; } (no named members), empty union U. SafeC empty structs
// fail (empty structs and enum-typed fields fail; a struct needs a
// field), so each empty type keeps its name with a single i32 dummy
// field: R3341/Anon3341(inner)/T3341 dummy 0 (T's zero-width bit-field
// `int : 0` has no named member -- the dummy stands for the memberless
// shape, value 0). S keeps the C nesting shape as a struct-in-struct
// field `inner` of the anonymous-empty type (named Anon3341). Empty
// union U becomes union U3341 { dummy: i32, f: f32 } (union with a
// dummy int lane). #if __STDC_VERSION__>=201112L kept (C11+ true).
// main is added (C has none) and constructs one of each checking the
// dummy fields are 0.
struct R3341 {
    dummy: i32,
}

struct Anon3341 {
    dummy: i32,
}

struct S3341 {
    inner: Anon3341,
}

struct T3341 {
    dummy: i32,
}

union U3341 {
    dummy: i32,
    f: f32,
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    var r: R3341 = R3341 { dummy: 0 };
    var s: S3341 = S3341 { inner: Anon3341 { dummy: 0 } };
    var t: T3341 = T3341 { dummy: 0 };
    var u: U3341 = U3341 { dummy: 0 };
    if (r.dummy != 0) { bad += 1; }
    if (s.inner.dummy != 0) { bad += 1; }
    if (t.dummy != 0) { bad += 1; }
    if (u.dummy != 0) { bad += 1; }
    return bad;
} }
