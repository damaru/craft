// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920922-1.c
// tags: portable c89 needs-libc
// c-note: K&R f normalized; *p++ is sequenced (shift the old value,
// c-note: then advance). 0x80000000UL goes through a u64 local.
// c-note: Pointer arithmetic/comparison is inside unsafe; the 0x81
// c-note: offset is 129.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(p: ptr c_ulong) -> ptr c_ulong {
    var q: ptr c_ulong = p;
    var a: c_ulong = 0;
    unsafe {
        a = (*q) >> 24;
        q = q + 1;
        return q + (a as usize);
    }
}
fn main() -> i32 {
    var xv: u64 = 2147483648;
    var x: c_ulong = xv as c_ulong;
    var fp: ptr c_ulong = f((&x) as ptr c_ulong);
    var expect: ptr c_ulong = null;
    unsafe {
        expect = ((&x) as ptr c_ulong) + 129;
        if (fp != expect) { abort(); }
    }
    exit(0);
    return 0;
}
