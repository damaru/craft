// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77929.c
// tags: portable c89
// c-note: bar is an extern C declaration because forward prototypes
// c-note: are rejected as definitions. The ternary for b is spelled
// c-note: with an if (y widens to i32 for the x < y comparison). The
// c-note: x >= 0 & b test keeps the single & on the i32 form of the
// c-note: predicate.
extern "C" {
    fn bar() -> void;
}
fn foo(x: i32, y: c_ushort) -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    if (y != (0 as c_ushort)) {
        b = ((x < (y as i32))) as i32;
    } else {
        b = ((a < 0)) as i32;
    }
    var ge: i32 = ((x >= 0)) as i32;
    if ((ge & b) != 0) {
        bar();
    }
}
