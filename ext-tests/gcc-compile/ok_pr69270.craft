// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69270.c
// tags: portable c99
// c-note: extern int *stepsizeTable has no extern-data form (TI-43), so it
// c-note: is a defined var global set to null. len is a var parameter
// c-note: because the loop decrements it. stepsizeTable[index] and *outp++
// c-note: are sequenced inside unsafe. !bufferstep is spelled bufferstep ==
// c-note: 0 cast to i32.
var stepsizeTable: ptr i32 = null;
fn adpcm_coder(outdata: ptr c_schar, var len: i32) -> void {
    var outp: ptr c_schar = null;
    var delta: i32 = 0;
    var outputbuffer: i32 = 0;
    var bufferstep: i32 = 0;
    outp = outdata;
    var step: i32 = 0;
    var index: i32 = 0;
    var diff: i32 = 0;
    while (len > 0) {
        delta = 0;
        if (diff >= step) {
            delta = 4;
        }
        unsafe {
            step = stepsizeTable[index as usize];
        }
        if (bufferstep != 0) {
            outputbuffer = (delta << 4) & 240;
        } else {
            unsafe {
                *outp = ((delta & 15) | outputbuffer) as c_schar;
                outp = outp + 1;
            }
        }
        bufferstep = (bufferstep == 0) as i32;
        len = len - 1;
    }
}
