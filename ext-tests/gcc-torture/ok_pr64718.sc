// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64718.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static/noinline/noclone dropped; global a is renamed ga
// c-note: and read in unsafe; the unsigned short casts are spelled
// c-note: through c_uint shifts; 0x1234/0x3412 are decimal literals;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 4660;
fn swap_fn(x: i32) -> i32 {
    var ux: c_ushort = x as c_ushort;
    return (((((ux as c_uint) << (8 as c_uint)) | ((ux as c_uint) >> (8 as c_uint))) as c_ushort) as i32);
}
fn main() -> i32 {
    var b: i32 = 4660;
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    if (swap_fn(av) != 13330) {
        abort();
    }
    if (swap_fn(b) != 13330) {
        abort();
    }
    return 0;
}
