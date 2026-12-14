// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3347.c
// tags: conformance c2y
// review: fixed reads of the two var struct globals moved into statement-form unsafe (ISS-173)
// c-note: upstream is -verify: `struct foo; static struct foo f1;` is
// a warning plus an error (tentative definition with internal linkage
// never completed), `extern struct foo f2;` is fine, and `struct bar`
// is the same warning but then completed by `struct bar { int x; };`
// so only the warning remains. SafeC has no incomplete/forward struct
// or extern object, so the never-completed foo shape is made well
// formed with a dummy i32 field (struct Foo3347 { dummy: i32 }) and a
// var f1 of it initialised to 0; the extern f2 object drops (no value
// to read; named here). bar is completed form-for-form as
// struct Bar3347 { x: i32 } with var b3347 initialised to 0. main is
// added (C has none) and checks the completed fields are 0.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
struct Foo3347 {
    dummy: i32,
}

struct Bar3347 {
    x: i32,
}

var f1: Foo3347 = Foo3347 { dummy: 0 };
var b3347: Bar3347 = Bar3347 { x: 0 };

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (f1.dummy != 0) { bad += 1; }
        if (b3347.x != 0) { bad += 1; }
    }
    return bad;
}
