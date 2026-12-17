// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-4.c
// tags: portable c89
// c-note: uninitialised locals are zero-initialised. r0[k=1]=0 and the
// c-note: k++/j++/i++ uses as values are sequenced explicitly.
fn foo() -> void {
    var r0: [8186]i32 = [0, ..];
    var r1: [2]i32 = [0, ..];
    var r2: [2]i32 = [0, ..];
    var bitm0: [2]i32 = [0, ..];
    var bitm1: [2]i32 = [0, ..];
    var bitm2: [2]i32 = [0, ..];
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    var m: i32 = 0;
    var n: i32 = 0;
    var m_max: i32 = 0;
    var f: i32 = 0;
    var fm: f64 = 0.0;
    var ft: f64 = 0.0;
    while (true) {
        if (m % 4 == 2) {
            m += 1;
        }
        if (m_max != 0 && m > m_max) {
            break;
        }
        fm = m as f64;
        k = 1;
        r0[k] = 0;
        bitm0[0] = 0;
        while (n % f == 0) {
            while (ft != 0.0 && ft < fm) {
                bitm1[i] = 0;
                r1[i] = 0;
            }
            while (r0[i] != 0 && r1[i] != 0) {
                if (r0[i] < r1[i]) {
                    bitm2[k] = bitm0[i];
                    r2[k] = 0;
                    k += 1;
                } else if (r0[i] > r1[j]) {
                    bitm2[k] = bitm1[j];
                    r2[k] = r1[j];
                    k += 1;
                    j += 1;
                } else {
                    bitm1[k] = bitm0[i];
                    r2[k] = r0[i];
                    k += 1;
                    i += 1;
                }
            }
        }
    }
}
