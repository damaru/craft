// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-21.c
// tags: portable c89
// c-note: K&R definition normalised to a typed parameter. The return
// c-note: of (int)(&u) is spelled address-first inside unsafe.
type t_alias = c_ushort;
struct foo_s {
    d: t_alias
}
fn bar(d: t_alias) -> i32 {
    var u: foo_s = foo_s { d: d };
    var r: i32 = 0;
    unsafe {
        r = ((&u) as ptr void) as i32;
    }
    return r;
}
