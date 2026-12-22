// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920728-1.c
// tags: portable c99 gcc-ext needs-libc
// c-note: The flexible-array struct { int dims[0]; } is spelled with
// c-note: [2]i32 because dims[1] is read; the read is unreachable for
// c-note: g() (the low-three-bits test returns first) but is kept in
// c-note: unsafe. The unreferenced label is dropped. ~4 in uchar is
// c-note: 251, written directly. 0xff000000L goes through a u64 local.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct a_s { dims: [2]i32 }
fn f(obj: c_ulong) -> i32 {
    var y: c_uchar = (obj >> 24) as c_uchar;
    y = y & 251;
    if (y == 0 || y != 251) { abort(); }
    var low: c_ulong = obj & 7;
    if (low != 7) { return 0; }
    var t: c_uchar = (obj >> 24) as c_uchar;
    if (t != 0 && t <= 3) { return 0; }
    var masku: u64 = 16777215;
    var addr: c_ulong = obj & (masku as c_ulong);
    var result: i32 = 0;
    unsafe {
        var ap: ptr a_s = addr as ptr a_s;
        result = (*ap).dims[1];
    }
    return result;
}
fn g() -> c_ulong {
    var v: u64 = 4278190080;
    return v as c_ulong;
}
fn main() -> i32 {
    var fr: i32 = f(g());
    exit(0);
    return 0;
}
