// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr28776-2.c
// tags: portable c89 gcc-ext
// c-note: the -fpermissive dg option is dropped; the state[a]
// c-note: row pointer is cast to ptr c_uchar inside unsafe to pass
// c-note: it where put_symbol expects an unsigned char *. The
// c-note: uninitialized const int e is zero-initialized; the
// c-note: uninitialized PlaneContext *p / RangeCoder *c pointers
// c-note: are null. Dereferences are inside unsafe. encode_line
// c-note: falls off the end in C; return 0 added.
struct RangeCoder {
    one_state: [256]c_uchar
}
struct PlaneContext {
    state: ptr [32]c_uint
}
fn put_rac(c: ptr RangeCoder, state: ptr c_uchar) -> void {
    unsafe {
        var idx: c_uchar = *state;
        *state = (*c).one_state[idx as usize];
    }
}
fn put_symbol(c: ptr RangeCoder, state: ptr c_uchar) -> void {
    const e: i32 = 0;
    put_rac(c, state);
    var i: i32 = e - 1;
    while (i >= 0) {
        var sp: ptr c_uchar = null;
        unsafe {
            sp = state + ((22 + i) as usize);
        }
        put_rac(c, sp);
        i -= 1;
    }
}
fn encode_line() -> i32 {
    var p: ptr PlaneContext = null;
    var c: ptr RangeCoder = null;
    var a: i32 = 0;
    var sp: ptr c_uchar = null;
    unsafe {
        var rows: ptr [32]c_uint = (*p).state;
        var rowp: ptr [32]c_uint = rows + (a as usize);
        sp = (&((*rowp)[0])) as ptr c_uchar;
    }
    put_symbol(c, sp);
    return 0;
}
