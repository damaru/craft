// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-12.c
// tags: portable c99
// c-note: dmax is read before it is written in C; it is
// c-note: zero-initialised here (SafeC locals need a value).
// c-note: Pointer indexing is inside unsafe; conditional
// c-note: expressions are sequenced as if statements.
fn foo(d1: ptr f64, d2: ptr f64, d3: ptr f64, num: i32, ip: ptr f64) -> f64 {
    var dmax: [3]f64 = [0.0, ..];
    for (var i: i32 = 0; i < num; i += 1) {
        var v0: f64 = 0.0;
        var v1: f64 = 0.0;
        var v2: f64 = 0.0;
        unsafe {
            v0 = d1[i as usize];
            v1 = d2[i as usize];
            v2 = d3[i as usize];
        }
        if (!(dmax[0] > v0)) {
            dmax[0] = v0;
        }
        if (!(dmax[1] > v1)) {
            dmax[1] = v1;
        }
        if (!(dmax[2] > v2)) {
            dmax[2] = v2;
        }
        unsafe {
            ip[i as usize] = dmax[2];
        }
    }
    return (dmax[0] + dmax[1]) + dmax[2];
}