// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr24930.c
// tags: portable c89 gcc-ext
// c-note: the noinline attribute on the extern declaration is
// c-note: dropped and the declaration merges into the definition
// c-note: (forward declarations are not expressible, TI-16).
// c-note: buf = argv[1] and the buf[0]/buf[1] reads are inside unsafe.
fn foo(u: i32) -> i32 {
    return 0;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var buf: ptr const c_char = null;
    unsafe {
        buf = argv[1];
    }
    var data: c_uint = 0;
    unsafe {
        var b0: c_uint = (buf[0]) as c_uint;
        var b1: c_uint = (buf[1]) as c_uint;
        data = ((b0 << (8 as c_uint)) + b1);
    }
    if ((data & (32768 as c_uint)) != (0 as c_uint)) {
        data = data & (32767 as c_uint);
        data = data ^ (32767 as c_uint);
        data = data + (1 as c_uint);
        data = data * ((0 as c_uint) - (1 as c_uint));
    }
    return foo(data as i32);
}
