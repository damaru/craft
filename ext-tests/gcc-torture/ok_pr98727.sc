// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98727.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. The computation is done in c_ulong as in
// c-note: C ((unsigned long) x * y, compared and divided unsigned,
// c-note: converted back to c_long on return). __LONG_MAX__ / 16 is
// c-note: built in u64: (((1 as u64) << 63) - 1) / 16.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_long, y: c_long) -> c_long {
    var z: c_ulong = (x as c_ulong) * (y as c_ulong);
    var q: c_ulong = z / (y as c_ulong);
    if ((x as c_ulong) != q) {
        return (0 as c_long) - (1 as c_long);
    }
    return z as c_long;
}
fn main() -> i32 {
    var lmax16: c_long = ((((1 as u64) << 63) - (1 as u64)) as c_long) / (16 as c_long);
    if (foo(4 as c_long, 24 as c_long) != (96 as c_long) || foo(124 as c_long, 126 as c_long) != ((124 as c_long) * (126 as c_long)) || foo(lmax16, 17 as c_long) != ((0 as c_long) - (1 as c_long))) {
        abort();
    }
    return 0;
}
