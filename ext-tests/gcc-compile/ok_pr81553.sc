// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr81553.c
// tags: portable c89
// c-note: The large ULL constant is held in a typed u64 local with
// c-note: no cast suffix (E313 rejects the cast form); d widens to
// c-note: u64 for the &. The shift amounts are spelled in the u64
// c-note: operand type. The expression groups as in C: ((~(big & d))
// c-note: << (0 >= a)) | ~d, narrowed back to i32 for b. All globals
// c-note: are accessed inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn foo() -> void {
    unsafe {
        d = ((1 >> c) >> 1);
        var big: u64 = 209883449764912897;
        var masked: u64 = (big & (d as u64));
        var sh: u64 = ((((0 >= a)) as i32) as u64);
        var lhs: u64 = ((~(masked)) << sh);
        var rhs: u64 = (((~d)) as u64);
        b = (((lhs | rhs)) as i32);
    }
}
