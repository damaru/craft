// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000403-1.c
// tags: portable c89 needs-libc
// c-note: (1UL << 63) - 0xfff has the LP64 value 0x7ffffffffffff001; it is
// c-note: written as a u64 const then cast because the const-item evaluator
// c-note: rejects a shift by 63 and c_ulong literals stop at 32 bits. aa/bb
// c-note: are never written and become const arrays. seqgt/seqgt2 return i32
// c-note: via an explicit as on the comparison.
const AA64: u64 = 0x7ffffffffffff001;
const aa: [1]c_ulong = [AA64 as c_ulong];
const bb: [1]c_ulong = [AA64 as c_ulong];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn seqgt(a: c_ulong, win: c_ushort, b: c_ulong) -> i32 {
    return ((((a + (win as c_ulong)) - b) as c_long) > 0) as i32;
}
fn seqgt2(a: c_ulong, win: c_ushort, b: c_ulong) -> i32 {
    var l: c_long = ((a + (win as c_ulong)) - b) as c_long;
    return (l > 0) as i32;
}
fn main() -> i32 {
    if (seqgt(aa[0], 0x1000 as c_ushort, bb[0]) == 0 || seqgt2(aa[0], 0x1000 as c_ushort, bb[0]) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
