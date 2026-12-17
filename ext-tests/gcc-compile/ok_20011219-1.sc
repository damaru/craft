// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011219-1.c
// tags: portable c89
// c-note: baz is an extern "C" declaration returning ptr void, cast to
// c-note: the row/pointer types inside unsafe. All pointer arithmetic
// c-note: and indexing on m and the rows is inside unsafe. Array
// c-note: parameters w/y/z decay to ptr f64. static inline is a plain fn.
extern "C" {
    fn baz(n: c_ulong) -> ptr void;
}
fn bar(w: c_long, x: c_long, y: c_long, z: c_long) -> ptr ptr f64 {
    var a: c_long = x - w + 1;
    var b: c_long = z - y + 1;
    var m: ptr ptr f64 = null;
    var szp: usize = sizeof(ptr f64);
    var szd: usize = sizeof(f64);
    unsafe {
        m = baz((szp * ((a + 1) as usize)) as c_ulong) as ptr ptr f64;
        m = m + 1;
        m = m - (w as usize);
        var row: ptr f64 = baz((szd * (((a * b) + 1) as usize)) as c_ulong) as ptr f64;
        m[w as usize] = row;
        m[w as usize] = m[w as usize] + 1;
        m[w as usize] = m[w as usize] - (y as usize);
        var i: c_long = w + 1;
        while (i <= x) {
            m[i as usize] = m[(i - 1) as usize] + (b as usize);
            i += 1;
        }
    }
    return m;
}
fn foo(w: ptr f64, x: i32, y: ptr f64, z: ptr f64) -> void {
    var a: ptr ptr f64 = bar(1, 50, 1, 50);
    var i: i32 = 1;
    unsafe {
        while (i <= x) {
            a[1 as usize][i as usize] = -w[(x - i) as usize] / w[x as usize];
            i += 1;
        }
    }
}
