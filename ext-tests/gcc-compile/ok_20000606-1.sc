// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000606-1.c
// tags: portable c89
// c-note: the typedef foo alias is dropped (only the extern bar used
// c-note: it); extern bar becomes an item-level var, since extern
// c-note: blocks accept only fn and type members.
struct _foo { a: i32 }
var bar: _foo = _foo { a: 0 };
fn baz() -> void {
    unsafe {
        bar.a = 0;
    }
}
