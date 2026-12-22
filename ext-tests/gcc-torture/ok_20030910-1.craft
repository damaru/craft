// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030910-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex double is rewritten as a struct pair dc_t with re/im
// c-note: fields; __real dc becomes the re field and taking its address via
// c-note: a ptr f64, with the dereference store and field read in unsafe.
struct dc_t { re: f64, im: f64 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var dc: dc_t = dc_t { re: 0.0, im: 0.0 };
    var dp: ptr f64 = null;
    unsafe {
        dp = (&dc.re) as ptr f64;
        *dp = 3.14;
        if (dc.re != 3.14) {
            abort();
        }
    }
    exit(0);
    return 0;
}
