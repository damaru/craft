// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47428.c
// tags: portable c89 gcc-ext
// c-note: dg lines (untyped_assembly, -fpermissive) are dropped.
// c-note: definitions are reordered (baz, bar, fnx, foo) because
// c-note: SafeC has no forward declarations; the function named fn
// c-note: is renamed fnx (keyword). foo calls fn(0) with the second
// c-note: argument missing in C; concretised to 0. The GNU
// c-note: 0 ?: baz(0, 0) is the baz call itself. The write to the
// c-note: var global b is inside unsafe.
struct S {
    s: i32
}
var a: S = S { s: 0 };
var b: i32 = 0;
fn baz(x: i32, var y: i32) -> i32 {
    var i: i32 = 0;
    for (i = 0; i < 1; i = 1) {
        for (y = 0; y < 1; y = 1) { }
    }
    return y;
}
fn bar(x: S) -> void {
    while (true) {
        while (x.s != 0) {
            var bv: i32 = baz(0, 0);
            unsafe {
                b = bv;
            }
        }
    }
}
fn fnx(x: i32, y: i32) -> i32 {
    if (baz(baz(0, x), 0) != 0) {
        return 0;
    } else {
        var av: S = S { s: 0 };
        unsafe {
            av = a;
        }
        bar(av);
    }
    return 0;
}
fn foo() -> void {
    var r: i32 = fnx(0, 0);
}
