// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr61222-2.c
// tags: portable c89
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
fn main() -> i32 {
    var c: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        c = ((a != 0) && (1 != 0)) as i32;
        bv = b;
    }
    var shamt: i32 = (((c | (bv - 842)) << 1) + 1);
    unsafe {
        d = 1 << shamt;
    }
    return 0;
}
