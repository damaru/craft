// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38857.c
// tags: portable c89
// c-note: the uninitialised locals size, b and prev are zero/null
// c-note: initialised. The for loops are rewritten as while loops with
// c-note: the updates sequenced explicitly; pointer dereferences and
// c-note: the b increment are inside unsafe. inline is dropped.
const vs_total_ac_bits: i32 = 2680;
struct EncBlockInfo {
    mb: [64]c_short,
    next: [64]c_uchar
}
fn dv_guess_qnos(blks: ptr EncBlockInfo, qnos: ptr i32) -> void {
    var size: [5]i32 = [0, ..];
    var a: i32 = 2;
    var prev: i32 = 0;
    var b: ptr EncBlockInfo = null;
    var again: bool = true;
    while (again) {
        for (var j: i32 = 0; j < 30; j += 1) {
            unsafe {
                b = b + 1;
            }
            var kk: i32 = 0;
            unsafe {
                kk = ((*b).next[prev as usize]) as i32;
            }
            while (kk < 64) {
                unsafe {
                    var mbk: c_short = (*b).mb[kk as usize];
                    if ((mbk as i32) < a && (mbk as i32) > (0 - a)) {
                        (*b).next[prev as usize] = (*b).next[kk as usize];
                    } else {
                        prev = kk;
                    }
                }
                unsafe {
                    kk = ((*b).next[kk as usize]) as i32;
                }
            }
        }
        a += a;
        again = (a == 2) || (vs_total_ac_bits < size[0]);
    }
}
