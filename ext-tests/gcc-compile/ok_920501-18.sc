// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-18.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definition normalised to a
// c-note: typed i32 parameter. The local union named x (shadowing
// c-note: the function) is renamed xu. Union field reads/writes are
// c-note: sequenced inside unsafe; the for loop is a while loop.
union uu {
    i: i32,
    f: f32
}
fn x(p: i32) -> i32 {
    var xu: uu = uu { i: 0 };
    while (true) {
        var cond: bool = false;
        unsafe {
            cond = xu.i < p;
        }
        if (!cond) {
            break;
        }
        var fv: f32 = 0.0;
        unsafe {
            fv = xu.f;
        }
        if (fv > (3.0 as f32)) {
            break;
        }
        unsafe {
            xu.i = xu.i + 1;
        }
    }
    return 0;
}
