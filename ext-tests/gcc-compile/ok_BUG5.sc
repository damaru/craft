// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG5.c
// tags: portable c89 gcc-ext needs-libc
// c-note: enum tag bar is renamed bar_e (it collides with the fn
// c-note: bar in the shared tag/value namespace). Enum members are
// c-note: qualified. The var global foo is read inside unsafe
// c-note: (E401). The two fall-through cases become one or-pattern
// c-note: arm (no default arm: the two members cover the enum).
// c-note: __builtin_printf becomes printf via cinclude stdio.h.
use io = cinclude("stdio.h");
enum bar_e { one, two }
var foo: bar_e = bar_e.one;
fn bar() -> void {
    var fv: bar_e = bar_e.one;
    unsafe {
        fv = foo;
    }
    match (fv) {
        bar_e.one | bar_e.two => { io.printf("one to two\n"); }
    }
}
