// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97073.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the nested struct inside the union becomes a named struct
// c-note: Tj declared before the union; noinline/noclone are dropped.
// c-note: all union field accesses are inside unsafe.
type L = c_ulonglong;
struct Tj { k: c_uint, l: L }
union Uu { i: L, j: Tj }
var u_g: Uu = Uu { i: 0 as L };
extern "C" {
    fn abort() -> void;
}
fn foo(x: L) -> void {
    unsafe {
        u_g.j.l = u_g.i & x;
    }
}
fn main() -> i32 {
    unsafe {
        u_g.i = 5 as L;
    }
    foo((0 as L) - (1 as L));
    var lv: L = 0 as L;
    unsafe {
        lv = u_g.j.l;
    }
    if (lv != (5 as L)) {
        abort();
    }
    return 0;
}
