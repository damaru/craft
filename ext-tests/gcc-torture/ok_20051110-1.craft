// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051110-1.c
// tags: portable c89 needs-libc
// c-note: C long/unsigned long become c_long/c_ulong; global bytes accesses
// c-note: are inside unsafe.
var bytes: [5]c_uchar = [0, ..];
extern "C" {
    fn abort() -> void;
}
fn add_unwind_adjustsp(offset: c_long) -> void {
    var n: i32 = 0;
    var o: c_ulong = ((offset - (0x204 as c_long)) >> (2 as c_long)) as c_ulong;
    unsafe {
        while (o != 0 as c_ulong) {
            bytes[n] = (o & (0x7f as c_ulong)) as c_uchar;
            o = o >> (7 as c_ulong);
            if (o != 0 as c_ulong) {
                bytes[n] = bytes[n] | (0x80 as c_uchar);
            }
            n += 1;
        }
    }
}
fn main() -> i32 {
    add_unwind_adjustsp(4132 as c_long);
    unsafe {
        if (bytes[0] != 0x88 as c_uchar || bytes[1] != 0x07 as c_uchar) {
            abort();
        }
    }
    return 0;
}
