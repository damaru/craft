// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bf.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the uint32/sint32 typedefs become c_ulong/c_long (the type
// c-note: spellings in C). The shift counts o5/w5 (unsigned) are
// c-note: widened to i32 locals and (-o5-w5)&31 is written (0-o-w)&31;
// c-note: the ternaries become if/else returns. clr is declared
// c-note: extern "C" (a bodiless prototype has no SafeC form);
// c-note: atoi comes from cinclude stdlib.h. __builtin_printf
// c-note: becomes printf via cinclude stdio.h. 0xffffffff is built
// c-note: as (0-1) (E313). main falls off the end; return 0 added.
use io = cinclude("stdio.h");
use sl = cinclude("stdlib.h");
type uint32 = c_ulong;
type sint32 = c_long;
extern "C" {
    fn clr(a: c_int, b: c_int, c: c_int) -> c_int;
}
fn ext(src: sint32, o5: c_uint, w5: c_uint) -> uint32 {
    var o: i32 = o5 as i32;
    var w: i32 = w5 as i32;
    if (w5 == (0 as c_uint)) {
        return (src >> o) as uint32;
    }
    var sh: i32 = (0 - o - w) & 31;
    return ((src << sh) >> (32 - w)) as uint32;
}
fn extu(src: uint32, o5: c_uint, w5: c_uint) -> uint32 {
    var o: i32 = o5 as i32;
    var w: i32 = w5 as i32;
    if (w5 == (0 as c_uint)) {
        return src >> o;
    }
    var sh: i32 = (0 - o - w) & 31;
    return (src << sh) >> (32 - w);
}
fn mak(src: uint32, o5: c_uint, w5: c_uint) -> uint32 {
    var o: i32 = o5 as i32;
    var w: i32 = w5 as i32;
    if (w5 == (0 as c_uint)) {
        return src << o;
    }
    var sh: i32 = (0 - o - w) & 31;
    return (src << (32 - w)) >> sh;
}
fn rot(src: uint32, o5: c_uint) -> uint32 {
    var o: i32 = o5 as i32;
    var sh: i32 = (0 - o) & 31;
    return (src >> o) | (src << sh);
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var a1: ptr c_char = null;
    var a2: ptr c_char = null;
    var av1: c_int = 0;
    var av2: c_int = 0;
    unsafe {
        a1 = argv[(1 as usize)];
        a2 = argv[(2 as usize)];
        av1 = sl.atoi(a1 as ptr const c_char);
        av2 = sl.atoi(a2 as ptr const c_char);
    }
    var m: c_int = 0 - 1;
    io.printf("%x\n", clr(m, av2, av1));
    return 0;
}
