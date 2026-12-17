// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-4.c
// tags: portable c89 needs-cpp
// c-note: the threader comment is dropped. digit, val and
// c-note: result are read uninitialised in C; they are
// c-note: zero-initialised here. The cache array decays via
// c-note: (&cache[0]) as ptr c_uchar; the c_ulong return is
// c-note: cast to i32 for result.
extern "C" {
    fn powi_lookup_cost(v: c_ulong, cache: ptr c_uchar) -> c_ulong;
}
fn powi_cost(n: c_long) -> void {
    var cache: [256]c_uchar = [0, ..];
    var digit: c_ulong = 0;
    var val: c_ulong = 0;
    var result: i32 = 0;
    while (val >= (256 as c_ulong)) {
        var odd: bool = false;
        unsafe {
            odd = ((val & (1 as c_ulong)) != (0 as c_ulong));
        }
        if (odd) {
            var cp: ptr c_uchar = (&cache[0]) as ptr c_uchar;
            var cost: i32 = (powi_lookup_cost(digit, cp) as i32);
            result = (((result + cost) + 3) + 1);
        } else {
            unsafe {
                val = (val >> (1 as c_ulong));
            }
        }
    }
}