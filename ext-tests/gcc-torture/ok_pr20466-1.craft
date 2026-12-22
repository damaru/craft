// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20466-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. All pointer parameters are
// c-note: copied to locals before dereference writes, inside unsafe
// c-note: (**ipp, *ipp, *i3).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(ipp: ptr ptr i32, i1p: ptr i32, i2p: ptr i32, i3: ptr ptr i32, i4: ptr ptr i32) -> i32 {
    var ippl: ptr ptr i32 = ipp;
    var i1l: ptr i32 = i1p;
    var i2l: ptr i32 = i2p;
    var i3l: ptr ptr i32 = i3;
    var i4l: ptr ptr i32 = i4;
    unsafe {
        **ippl = *i1l;
        *ippl = i2l;
        *i3l = *i4l;
        **ippl = 99;
    }
    return 3;
}
fn main() -> i32 {
    var i: i32 = 42;
    var i1: i32 = 66;
    var i2: i32 = 1;
    var i3: i32 = -1;
    var i4: i32 = 55;
    var ip: ptr i32 = (&i) as ptr i32;
    var i3p: ptr i32 = (&i3) as ptr i32;
    var i4p: ptr i32 = (&i4) as ptr i32;
    f((&ip) as ptr ptr i32, (&i1) as ptr i32, (&i2) as ptr i32, (&i3p) as ptr ptr i32, (&i4p) as ptr ptr i32);
    if (i != 66 || ip != ((&i2) as ptr i32) || i2 != 99 || i3 != -1 || i3p != i4p || i4 != 55) { abort(); }
    exit(0);
    return 0;
}
