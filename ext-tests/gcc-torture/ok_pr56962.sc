// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56962.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
// c-note: global v is renamed gv; the address &v[29] and all pointer
// c-note: indexing on the c_longlong pointer are inside unsafe.
// c-note: index arithmetic is done in c_long and converted to usize.
var gv: [144]c_longlong = [0 as c_longlong, ..];
extern "C" {
    fn abort() -> void;
}
fn bar_fn(x: ptr c_longlong) -> void {
    var tgt: ptr c_longlong = null;
    unsafe {
        tgt = (&gv[29]) as ptr c_longlong;
    }
    if (x != tgt) {
        abort();
    }
}
fn foo(x: ptr c_longlong, y: c_long, z: c_long) -> void {
    var a: c_longlong = 0 as c_longlong;
    var b: c_longlong = 0 as c_longlong;
    var cv: c_longlong = 0 as c_longlong;
    unsafe {
        a = x[((z * (4 as c_long)) + (y * (3 as c_long))) as usize];
        b = x[((z * (5 as c_long)) + (y * (3 as c_long))) as usize];
        cv = x[((z * (5 as c_long)) + (y * (4 as c_long))) as usize];
        x[(y * (4 as c_long)) as usize] = a;
        var bp: ptr c_longlong = (&x[((z * (5 as c_long)) + y) as usize]) as ptr c_longlong;
        bar_fn(bp);
        x[((z * (5 as c_long)) + (y * (5 as c_long))) as usize] = b + cv;
    }
}
fn main() -> i32 {
    var vp: ptr c_longlong = null;
    unsafe {
        vp = (&gv[0]) as ptr c_longlong;
    }
    foo(vp, (24 as i32) as c_long, (1 as i32) as c_long);
    return 0;
}
