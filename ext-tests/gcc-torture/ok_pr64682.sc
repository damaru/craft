// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64682.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b are renamed ga/gb and whole main is in unsafe;
// c-note: the inner for loop over the zero global a becomes a while
// c-note: loop; the assignment 1 % (unsigned)*c | 5 is sequenced
// c-note: with explicit casts; noinline/noclone dropped;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 1;
fn foo_fn(x: i32) -> void {
    if (x != 5) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 56; i += 1) {
            while (ga != 0) {
                ga -= 1;
            }
        }
        var cp: ptr i32 = (&gb) as ptr i32;
        if ((*cp != 0)) {
            var cv: i32 = *cp;
            var rhs: c_uint = (((1 as c_uint) % (cv as c_uint)) | (5 as c_uint));
            *cp = rhs as i32;
        }
        var bv: i32 = gb;
        foo_fn(bv);
    }
    return 0;
}
