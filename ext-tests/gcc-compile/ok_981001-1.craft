// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981001-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_exit(0) is incidental and becomes the return from
// c-note: main. Reads and writes of the var globals are inside unsafe,
// c-note: sequenced through a bool temporary for the condition.
var code: c_ushort = 0;
var low: c_ushort = 16384;
var high: c_ushort = 45056;
fn main() -> i32 {
    var cond: bool = false;
    unsafe {
        cond = (((high & 32768) != (low & 32768)) && ((low & 16384) == 16384) && ((high & 16384) == 0));
    }
    if (cond) {
        unsafe {
            code = code ^ (16384 as c_ushort);
            low = low | (16384 as c_ushort);
        }
    }
    return 0;
}
