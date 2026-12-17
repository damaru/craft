// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20180112-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: typedef __UINT32_TYPE__ u32 becomes type u32v = c_uint
// c-note: (u32 is a prelude name in SafeC); volatile
// c-note: dropped; __attribute__((noinline)) dropped; 0xFFFFffff and
// c-note: 0xEEEEeeee are built from 16-bit chunks because large literals
// c-note: in c_uint are rejected; *result = tt is in unsafe.
extern "C" {
    fn abort() -> void;
}
type u32v = c_uint;
fn bug(result: ptr u32v) -> u32v {
    var ss: u32v = (0 as u32v) - (1 as u32v);
    var dd: u32v = ((0xeeee as u32v) << (16 as u32v)) | (0xeeee as u32v);
    var tt: u32v = dd & (0x00800000 as u32v);
    var r: u32v = tt << (8 as u32v);
    r = (r >> (31 as u32v)) | (r << (1 as u32v));
    var u: u32v = r ^ ss;
    var off: u32v = u >> (1 as u32v);
    unsafe {
        *result = tt;
    }
    return off;
}
fn main() -> i32 {
    var l: u32v = 0;
    var off: u32v = bug((&l) as ptr u32v);
    if (off != (0x7fffffff as u32v)) {
        abort();
    }
    return 0;
}
