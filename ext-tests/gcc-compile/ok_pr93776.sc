// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93776.c
// tags: portable c89
// c-note: the empty struct becomes empty_s; the struct tag z
// c-note: and the variable z share a namespace in SafeC, so
// c-note: the types are renamed z_s/s_s and the locals zv/z2v.
// c-note: The undefined bar/baz become extern "C".
struct empty_s {
}
struct s_s {
    i: i32
}
struct z_s {
    j: i32,
    e: empty_s,
    s: s_s,
    k: i32
}
extern "C" {
    fn bar(v: z_s) -> void;
    fn baz(i: i32) -> void;
}
fn foo() -> void {
    var zv: z_s = z_s { j: 0, e: empty_s { }, s: s_s { i: 0 }, k: 0 };
    var z2v: z_s = z_s { j: 0, e: empty_s { }, s: s_s { i: 0 }, k: 0 };
    zv.k = 8;
    z2v.s.i = 1;
    zv = z2v;
    bar(zv);
    zv.e = empty_s { };
    baz(zv.k);
}
