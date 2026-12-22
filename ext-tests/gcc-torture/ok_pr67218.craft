// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr67218.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the hex float 0x1.fffep31 is the exact value
// c-note: 0xffff0000 as f64, composed through a u64 local; the
// c-note: 0xffff0000 mask is composed byte-wise in c_uint; the
// c-note: noreturn attribute and noinline/noclone are dropped;
// c-note: abort comes from an extern "C" block.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: c_uint) -> f64 {
    var uv: c_uint = x | (((255 as c_uint) << (24 as c_uint)) | ((255 as c_uint) << (16 as c_uint)));
    var fv: f32 = uv as f32;
    return fv as f64;
}
fn main() -> i32 {
    var evu: u64 = 0xffff0000;
    var expd: f64 = evu as f64;
    if (foo_fn(1 as c_uint) != expd) {
        abort();
    }
    return 0;
}
